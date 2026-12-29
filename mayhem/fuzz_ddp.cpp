/* DDP (Distributed Display Protocol) UDP packet handler: DDPServer::onPacket().
 * onPacket() is private and normally reached from the UDP receive callback registered in begin();
 * the harness builds an AsyncUDPPacket from the fuzz bytes (what the socket loop would deliver) and
 * calls it directly. `private` is only opened for this include, nothing in the project is changed. */
#include <stdint.h>
#include <string.h>
#include <vector>

#define private public
#include <DDPServer.h>
#undef private

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* The packet is handed over in a heap buffer of exactly the received size (like a UDP datagram). */
    std::vector<uint8_t> buffer(data, data + size);
    uint8_t              dummy = 0U;
    volatile uint32_t    sink  = 0U;

    DDPServer server;

    /* Consumers: they only touch the header values and the size, never the payload bytes. */
    server.registerDDPCallback([&sink](DDPServer::Format format, uint32_t offset, uint8_t bitsPerPixelElement, uint8_t* payload, uint16_t payloadSize, bool isFinal) {
        uint32_t sum = static_cast<uint32_t>(format) + offset + bitsPerPixelElement + (isFinal ? 1U : 0U);
        /* Only the size is used: reading payload bytes here would report the app's bad size as a harness crash. */
        (void)payload;
        sink = sink + sum + payloadSize;
    });
    server.registerDMXCallback([&sink](uint32_t universe, uint8_t startCode, uint8_t* payload, uint16_t payloadSize) {
        uint32_t sum = universe + startCode;
        /* Only the size is used: reading payload bytes here would report the app's bad size as a harness crash. */
        (void)payload;
        sink = sink + sum + payloadSize;
    });

    AsyncUDPPacket packet(nullptr, (0U == size) ? &dummy : buffer.data(), size, IPAddress(), 4048U, IPAddress(), 4048U);

    /* A few packets in a row: the sequence number state is part of the protocol. */
    server.onPacket(packet);
    server.onPacket(packet);
    return 0;
}
