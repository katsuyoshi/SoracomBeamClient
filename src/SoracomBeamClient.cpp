#include "SoracomBeamClient.h"
#include <time.h>

SoracomBeamClient::SoracomBeamClient(HardwareSerial& serial, int rxPin, int txPin, long baud)
    : _serial(serial)
    , _rxPin(rxPin)
    , _txPin(txPin)
    , _baud(baud)
    , _modem(serial)
    , _client(_modem)
    , _host("beam.soracom.io")
    , _port(23080)
    , _responseTimeoutMs(30000)
    , _queueLen(0)
{
}

bool SoracomBeamClient::begin(const char* apn, const char* user, const char* pass) {
    _serial.begin(_baud, SERIAL_8N1, _rxPin, _txPin);
    delay(3000);

    Serial.println("Initializing modem...");
    if (!_modem.restart()) {
        Serial.println("Modem restart failed. Trying init...");
        if (!_modem.init()) {
            Serial.println("Modem init failed.");
            return false;
        }
    }

    String modemInfo = _modem.getModemInfo();
    Serial.print("Modem: ");
    Serial.println(modemInfo);

    // Set Cat-M1 preferred mode
    _modem.sendAT("+CMNB=1");
    _modem.waitResponse();

    Serial.print("Waiting for network...");
    if (!_modem.waitForNetwork(120000L)) {
        Serial.println(" failed.");
        return false;
    }
    Serial.println(" OK");

    Serial.print("Signal quality: ");
    Serial.println(_modem.getSignalQuality());

    Serial.print("Connecting to APN...");
    if (!_modem.gprsConnect(apn, user, pass)) {
        Serial.println(" failed.");
        return false;
    }
    Serial.println(" OK");

    return true;
}

void SoracomBeamClient::setEndpoint(const char* host, int port) {
    _host = host;
    _port = port;
}

void SoracomBeamClient::setResponseTimeout(unsigned long ms) {
    _responseTimeoutMs = ms;
}

bool SoracomBeamClient::enqueueTx(uint8_t channel, int32_t value) {
    if (_queueLen >= SORACOM_MAX_QUEUE) return false;
    ChannelEntry& e = _queue[_queueLen++];
    e.channel = channel;
    e.type = ValueType::I32;
    e.value.i32 = value;
    return true;
}

bool SoracomBeamClient::enqueueTx(uint8_t channel, uint32_t value) {
    if (_queueLen >= SORACOM_MAX_QUEUE) return false;
    ChannelEntry& e = _queue[_queueLen++];
    e.channel = channel;
    e.type = ValueType::U32;
    e.value.u32 = value;
    return true;
}

bool SoracomBeamClient::enqueueTx(uint8_t channel, int64_t value) {
    if (_queueLen >= SORACOM_MAX_QUEUE) return false;
    ChannelEntry& e = _queue[_queueLen++];
    e.channel = channel;
    e.type = ValueType::I64;
    e.value.i64 = value;
    return true;
}

bool SoracomBeamClient::enqueueTx(uint8_t channel, uint64_t value) {
    if (_queueLen >= SORACOM_MAX_QUEUE) return false;
    ChannelEntry& e = _queue[_queueLen++];
    e.channel = channel;
    e.type = ValueType::U64;
    e.value.u64 = value;
    return true;
}

bool SoracomBeamClient::enqueueTx(uint8_t channel, float value) {
    if (_queueLen >= SORACOM_MAX_QUEUE) return false;
    ChannelEntry& e = _queue[_queueLen++];
    e.channel = channel;
    e.type = ValueType::F32;
    e.value.f32 = value;
    return true;
}

bool SoracomBeamClient::enqueueTx(uint8_t channel, double value) {
    if (_queueLen >= SORACOM_MAX_QUEUE) return false;
    ChannelEntry& e = _queue[_queueLen++];
    e.channel = channel;
    e.type = ValueType::F64;
    e.value.f64 = value;
    return true;
}

bool SoracomBeamClient::send() {
    if (_queueLen == 0) return true;

    Serial.println("Connecting to Soracom Beam...");
    if (!_client.connect(_host, _port)) {
        Serial.println("TCP connection failed.");
        return false;
    }

    String json = buildJson();
    Serial.printf("Sending %d bytes...\n", json.length());
    _client.print(json);

    // Wait for response
    unsigned long start = millis();
    while (_client.connected() && !_client.available() && millis() - start < _responseTimeoutMs) {
        delay(100);
    }

    unsigned long elapsed = millis() - start;
    if (!_client.available()) {
        Serial.printf("Response timeout (%lu ms, connected=%d)\n", elapsed, _client.connected());
    }

    while (_client.available()) {
        String line = _client.readStringUntil('\n');
        Serial.printf("Response (%lu ms): %s\n", elapsed, line.c_str());
    }

    _client.stop();
    Serial.println("TCP closed.");
    // モデムが TCP FIN を送信完了するまで待つ
    delay(1000);
    clearTx();
    return true;
}

void SoracomBeamClient::clearTx() {
    _queueLen = 0;
}

uint8_t SoracomBeamClient::getTxQueueLength() const {
    return _queueLen;
}

bool SoracomBeamClient::isConnected() {
    return _modem.isGprsConnected();
}

String SoracomBeamClient::getDateTimeRaw() {
    return _modem.getGSMDateTime(DATE_FULL);
}

bool SoracomBeamClient::getDateTime(int& year, int& month, int& day, int& hour, int& min, int& sec) {
    String dt = _modem.getGSMDateTime(DATE_FULL);
    if (dt.length() < 17) return false;

    // Format: "YY/MM/DD,HH:MM:SS+TZ"
    year  = 2000 + dt.substring(0, 2).toInt();
    month = dt.substring(3, 5).toInt();
    day   = dt.substring(6, 8).toInt();
    hour  = dt.substring(9, 11).toInt();
    min   = dt.substring(12, 14).toInt();
    sec   = dt.substring(15, 17).toInt();

    return (year >= 2000 && month >= 1 && month <= 12);
}

time_t SoracomBeamClient::getUnixTime() {
    int year, month, day, hour, min, sec;
    if (!getDateTime(year, month, day, hour, min, sec)) return 0;

    struct tm tm = {};
    tm.tm_year = year - 1900;
    tm.tm_mon  = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min  = min;
    tm.tm_sec  = sec;
    return mktime(&tm);
}

String SoracomBeamClient::buildJson() const {
    String json = "[";

    for (uint8_t i = 0; i < _queueLen; i++) {
        if (i > 0) json += ",";

        const ChannelEntry& e = _queue[i];
        json += "{\"ch\":";
        json += e.channel;
        json += ",\"type\":\"";

        switch (e.type) {
            case ValueType::I32: json += "i32"; break;
            case ValueType::U32: json += "u32"; break;
            case ValueType::I64: json += "i64"; break;
            case ValueType::U64: json += "u64"; break;
            case ValueType::F32: json += "f32"; break;
            case ValueType::F64: json += "f64"; break;
        }

        json += "\",\"value\":";

        switch (e.type) {
            case ValueType::I32: json += e.value.i32; break;
            case ValueType::U32: json += e.value.u32; break;
            case ValueType::I64: json += (long)e.value.i64; break;
            case ValueType::U64: json += (unsigned long)e.value.u64; break;
            case ValueType::F32: json += String(e.value.f32, 6); break;
            case ValueType::F64: json += String(e.value.f64, 6); break;
        }

        json += "}";
    }

    json += "]";
    return json;
}
