// Local addition to pinned SonyBridge Headphones.cpp. Uses its MIT-licensed parser.
// These reads are independent; an unavailable lock query cannot invalidate a device list.
void Headphones::requestPlaybackDevices()
{
    using namespace V2Table2Command;
    bool withCod = false;
    {
        std::lock_guard guard(_propertyMtx);
        _hasPairedDevices = false;
        _pairedDevices.clear();
        auto has = [&](unsigned char f) {
            return std::find(_table2Functions.begin(), _table2Functions.end(), f) != _table2Functions.end();
        };
        if (!_table2Supported || !_table2FunctionsRead)
            throw std::runtime_error("Table 2 capabilities unavailable; run capabilities or reopen");
        withCod = has(FN_DEVICES_WITH_COD) || has(FN_DEVICES_WITH_COD_LE);
        if (!withCod && !has(FN_DEVICES_CLASSIC))
            throw std::runtime_error("Device-list capability not advertised");
    }
    unsigned char type = withCod ? PERI_DEVICES_WITH_COD : PERI_DEVICES_CLASSIC;
    auto resp = _conn.sendCommandAndReadResponse({(char)PERI_GET_PARAM, (char)type}, PERI_RET_PARAM, type, DATA_TYPE::DATA_MDR_NO2);
    std::vector<PairedDevice> devices;
    if (!parsePairedDevices(resp, withCod, devices))
        throw std::runtime_error("Malformed device-list response");
    std::lock_guard guard(_propertyMtx);
    _pairedDevices = std::move(devices);
    _hasPairedDevices = true;
}

void Headphones::requestPlaybackPin()
{
    using namespace V2Table2Command;
    {
        std::lock_guard guard(_propertyMtx);
        _hasPlaybackPinState = false;
        if (!_table2Supported || std::find(_table2Functions.begin(), _table2Functions.end(), FN_SOURCE_SWITCH) == _table2Functions.end())
            throw std::runtime_error("Source-switch capability unavailable");
    }
    auto resp = _conn.sendCommandAndReadResponse({(char)PERI_GET_PARAM, (char)PERI_SOURCE_SWITCH}, PERI_RET_PARAM, PERI_SOURCE_SWITCH, DATA_TYPE::DATA_MDR_NO2);
    if (resp.size() < 3 || (resp[2] != 0 && resp[2] != 1))
        throw std::runtime_error("Malformed playback-lock response");
    std::lock_guard guard(_propertyMtx);
    _playbackPinned = resp[2] == 0;
    _hasPlaybackPinState = true;
}
