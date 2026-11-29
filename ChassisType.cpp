#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wbemidl.h>
#include <wrl/client.h>
#include <cstring>
#include <string>
#include <vector>

#define PLUGIN_EXPORT extern "C" __declspec(dllexport)

namespace
{
using Microsoft::WRL::ComPtr;

constexpr const wchar_t* English[] = {
    L"Unavailable", L"Other", L"Unknown", L"Desktop", L"Low-Profile Desktop",
    L"Pizza Box", L"Mini Tower", L"Tower", L"Portable", L"Laptop", L"Notebook",
    L"Handheld", L"Docking Station", L"All-in-One", L"Subnotebook",
    L"Space-Saving Chassis", L"Lunchbox Chassis", L"Main Server Chassis",
    L"Expansion Chassis", L"Subchassis", L"Bus Expansion Chassis",
    L"Peripheral Chassis", L"RAID Chassis", L"Rack-Mount Chassis", L"Sealed-Case PC",
    L"Multi-System Chassis", L"CompactPCI", L"AdvancedTCA", L"Blade Server",
    L"Blade Enclosure", L"Tablet", L"Convertible", L"Detachable", L"IoT Gateway",
    L"Embedded PC", L"Mini PC", L"Stick PC"
};

constexpr const wchar_t* German[] = {
    L"Nicht verf�gbar", L"Andere Bauform", L"Unbekannt", L"Desktop", L"Flacher Desktop",
    L"Pizza-Box-Geh�use", L"Mini-Tower", L"Tower", L"Tragbarer PC", L"Laptop", L"Notebook",
    L"Handger�t", L"Dockingstation", L"All-in-One", L"Subnotebook",
    L"Platzsparendes Geh�use", L"Lunchbox-Geh�use", L"Server-Hauptgeh�use",
    L"Erweiterungsgeh�use", L"Untergeh�use", L"Bus-Erweiterungsgeh�use",
    L"Peripheriegeh�use", L"RAID-Geh�use", L"Rack-Geh�use", L"PC mit versiegeltem Geh�use",
    L"Geh�use f�r mehrere Systeme", L"CompactPCI", L"AdvancedTCA", L"Blade-Server",
    L"Blade-Geh�use", L"Tablet", L"Convertible", L"Ger�t mit abnehmbarer Tastatur",
    L"IoT-Gateway", L"Embedded-PC", L"Mini-PC", L"Stick-PC"
};
static_assert(_countof(English) == 37 && _countof(German) == 37);

// RawSMBIOSData has an eight-byte header followed by the SMBIOS structures.
constexpr size_t HeaderSize = 8;

unsigned ParseChassisType(const BYTE* data, size_t size)
{
    if (size < HeaderSize) return 0;
    DWORD length = 0;
    std::memcpy(&length, data + 4, sizeof(length));
    if (length > size - HeaderSize) return 0;

    const BYTE* record = data + HeaderSize;
    const BYTE* end = record + length;
    while (end - record >= 4)
    {
        const BYTE type = record[0];
        const BYTE formattedLength = record[1];
        if (formattedLength < 4 || formattedLength > end - record || type == 127) break;
        if (type == 3 && formattedLength >= 6)
        {
            // Bit 7 denotes a chassis lock. Bits 0 through 6 contain the type.
            return record[5] & 0x7F;
        }

        record += formattedLength;
        while (end - record >= 2 && (record[0] != 0 || record[1] != 0)) ++record;
        if (end - record < 2) break;
        record += 2;
    }
    return 0;
}

unsigned ReadChassisType()
{
    constexpr DWORD provider = 0x52534D42; // 'RSMB'
    const UINT size = GetSystemFirmwareTable(provider, 0, nullptr, 0);
    if (size < HeaderSize) return 0;

    std::vector<BYTE> data(size);
    if (GetSystemFirmwareTable(provider, 0, data.data(), size) != size) return 0;
    return ParseChassisType(data.data(), data.size());
}

struct Variant
{
    VARIANT value{};
    ~Variant() { VariantClear(&value); }
};

struct BString
{
    BSTR value;
    explicit BString(const wchar_t* text) : value(SysAllocString(text)) {}
    ~BString() { SysFreeString(value); }
};

std::wstring LocalizedWmiLabel(unsigned code, LANGID language)
{
    if (code == 0 || code > 36) return {};

    // Read the exact language namespace so WMI cannot silently substitute English.
    wchar_t path[40];
    swprintf_s(path, L"ROOT\\CIMV2\\MS_%x", static_cast<unsigned>(language));
    const BString nameSpace(path);
    const BString className(L"Win32_SystemEnclosure");
    if (!nameSpace.value || !className.value) return {};

    ComPtr<IWbemLocator> locator;
    if (FAILED(CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(locator.GetAddressOf())))) return {};

    ComPtr<IWbemServices> service;
    if (FAILED(locator->ConnectServer(nameSpace.value, nullptr, nullptr, nullptr,
        WBEM_FLAG_CONNECT_USE_MAX_WAIT, nullptr, nullptr, service.GetAddressOf()))) return {};

    ComPtr<IWbemClassObject> definition;
    ComPtr<IWbemQualifierSet> qualifiers;
    if (FAILED(service->GetObject(className.value, 0, nullptr, definition.GetAddressOf(), nullptr)) ||
        FAILED(definition->GetPropertyQualifierSet(L"ChassisTypes", qualifiers.GetAddressOf()))) return {};

    Variant labels;
    if (FAILED(qualifiers->Get(L"Values", 0, &labels.value, nullptr)) ||
        labels.value.vt != (VT_ARRAY | VT_BSTR)) return {};

    LONG first = 0, last = -1;
    if (FAILED(SafeArrayGetLBound(labels.value.parray, 1, &first)) ||
        FAILED(SafeArrayGetUBound(labels.value.parray, 1, &last))) return {};

    // Legacy Windows metadata lists the first 24 values in SMBIOS order.
    LONG index = first + static_cast<LONG>(code) - 1;
    Variant map;
    if (SUCCEEDED(qualifiers->Get(L"ValueMap", 0, &map.value, nullptr)) &&
        map.value.vt == (VT_ARRAY | VT_BSTR))
    {
        LONG mapFirst = 0, mapLast = -1;
        if (FAILED(SafeArrayGetLBound(map.value.parray, 1, &mapFirst)) ||
            FAILED(SafeArrayGetUBound(map.value.parray, 1, &mapLast))) return {};

        const std::wstring key = std::to_wstring(code);
        index = last + 1;
        for (LONG i = mapFirst; i <= mapLast; ++i)
        {
            BString entry(nullptr);
            if (SUCCEEDED(SafeArrayGetElement(map.value.parray, &i, &entry.value)) &&
                entry.value && key == entry.value)
            {
                index = first + (i - mapFirst);
                break;
            }
        }
    }
    else if (last - first + 1 != 24)
    {
        return {};
    }

    if (index > last) return {};
    BString label(nullptr);
    if (FAILED(SafeArrayGetElement(labels.value.parray, &index, &label.value)) ||
        !label.value) return {};
    return label.value;
}

struct ComApartment
{
    HRESULT status = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ~ComApartment() { if (SUCCEEDED(status)) CoUninitialize(); }
};

struct Measure
{
    unsigned code = ReadChassisType();
    std::wstring label;
};

Measure MakeMeasure()
{
    Measure measure;
    const LANGID language = GetSystemDefaultUILanguage();
    const WORD primary = PRIMARYLANGID(language);
    if (primary != LANG_GERMAN && primary != LANG_ENGLISH && measure.code != 0)
    {
        ComApartment apartment;
        if (SUCCEEDED(apartment.status) || apartment.status == RPC_E_CHANGED_MODE)
        {
            measure.label = LocalizedWmiLabel(measure.code, language);
            if (measure.label.empty())
            {
                const LANGID defaultLanguage = MAKELANGID(primary, SUBLANG_DEFAULT);
                if (defaultLanguage != language)
                    measure.label = LocalizedWmiLabel(measure.code, defaultLanguage);
            }
        }
    }

    if (measure.label.empty())
    {
        const auto& labels = primary == LANG_GERMAN ? German : English;
        const unsigned index = measure.code < _countof(English) ? measure.code : 2;
        measure.label = labels[index];
    }
    return measure;
}

const Measure* AsMeasure(void* data)
{
    return static_cast<const Measure*>(data);
}
}

PLUGIN_EXPORT void Initialize(void** data, void*)
{
    try
    {
        *data = new Measure(MakeMeasure());
    }
    catch (...)
    {
        *data = nullptr;
    }
}

PLUGIN_EXPORT void Reload(void* data, void*, double* maxValue)
{
    const auto* measure = AsMeasure(data);
    *maxValue = measure && measure->code > 36 ? measure->code : 36;
}

PLUGIN_EXPORT double Update(void* data)
{
    const auto* measure = AsMeasure(data);
    return measure ? measure->code : 0;
}

PLUGIN_EXPORT LPCWSTR GetString(void* data)
{
    const auto* measure = AsMeasure(data);
    if (measure) return measure->label.c_str();
    return PRIMARYLANGID(GetSystemDefaultUILanguage()) == LANG_GERMAN ? German[0] : English[0];
}

PLUGIN_EXPORT void Finalize(void* data)
{
    delete AsMeasure(data);
}
