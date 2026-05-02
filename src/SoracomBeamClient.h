#ifndef SORACOM_BEAM_CLIENT_H
#define SORACOM_BEAM_CLIENT_H

#include <Arduino.h>
#include <TinyGsmClient.h>

#ifndef SORACOM_MAX_QUEUE
#define SORACOM_MAX_QUEUE 16
#endif

enum class ValueType : uint8_t {
    I32,
    U32,
    I64,
    U64,
    F32,
    F64
};

struct ChannelEntry {
    uint8_t channel;
    ValueType type;
    union {
        int32_t  i32;
        uint32_t u32;
        int64_t  i64;
        uint64_t u64;
        float    f32;
        double   f64;
    } value;
};

class SoracomBeamClient {
public:
    SoracomBeamClient(HardwareSerial& serial, int rxPin, int txPin, long baud = 57600);

    // Initialize modem and connect to Soracom network
    bool begin(const char* apn = "soracom.io",
               const char* user = "sora",
               const char* pass = "sora");

    // Set Beam TCP endpoint
    void setEndpoint(const char* host, int port);

    // Enqueue data to a channel (Sakura IO style)
    bool enqueueTx(uint8_t channel, int32_t value);
    bool enqueueTx(uint8_t channel, uint32_t value);
    bool enqueueTx(uint8_t channel, int64_t value);
    bool enqueueTx(uint8_t channel, uint64_t value);
    bool enqueueTx(uint8_t channel, float value);
    bool enqueueTx(uint8_t channel, double value);

    // Set response timeout (ms), default 30000
    void setResponseTimeout(unsigned long ms);

    // Send all queued data via TCP, then clear the queue
    bool send();

    // Clear the transmit queue
    void clearTx();

    // Get number of entries in the queue
    uint8_t getTxQueueLength() const;

    // Check if GPRS/LTE is connected
    bool isConnected();

    // Get network time as raw string (e.g. "26/03/26,14:50:33+36")
    String getDateTimeRaw();

    // Get network time as parsed values (returns true on success)
    bool getDateTime(int& year, int& month, int& day, int& hour, int& min, int& sec);

    // Get network time as Unix timestamp (seconds since 1970-01-01 UTC, 0 on failure)
    time_t getUnixTime();

private:
    HardwareSerial& _serial;
    int _rxPin;
    int _txPin;
    long _baud;

    TinyGsm _modem;
    TinyGsmClient _client;

    const char* _host;
    int _port;
    unsigned long _responseTimeoutMs;

    ChannelEntry _queue[SORACOM_MAX_QUEUE];
    uint8_t _queueLen;

    String buildJson() const;
};

#endif
