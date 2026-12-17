/*
 * NetworkBitStream.hpp
 * Provides enough of NetworkBitStream to compile against open.mp SDK.
 *
 * open.mp SDK forward-declares: class NetworkBitStream;
 * We provide the definition so our code compiles. The actual implementation
 * lives in the server runtime – we match the ABI by keeping the same layout
 * as the open.mp modified RakNet BitStream.
 *
 * Layout (from open.mp source / RakNet):
 *   uint32_t numberOfBitsUsed
 *   uint32_t numberOfBitsAllocated
 *   uint32_t readOffset              <- bits already read
 *   uint8_t* data
 *   bool     copyData
 *
 * We only call non-virtual helper methods, so vtable is not needed.
 * Credit: ArSheeranDev
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <cstdlib>

class NetworkBitStream
{
public:
    // ---- Internal state (must match open.mp's BitStream layout) ----
    uint32_t numberOfBitsUsed      { 0 };
    uint32_t numberOfBitsAllocated { 0 };
    uint32_t readOffset            { 0 };
    uint8_t* data                  { nullptr };
    bool     copyData              { true };
    // padding to 8-byte align
    uint8_t  _pad[3]               {};

    // ---- Accessors ----
    uint8_t*  GetData()              const { return data; }
    uint32_t  GetNumberOfBitsUsed()  const { return numberOfBitsUsed; }
    uint32_t  GetNumberOfBytesUsed() const { return (numberOfBitsUsed + 7) >> 3; }
    uint32_t  GetReadOffset()        const { return readOffset; }
    void      SetReadOffset(uint32_t v)    { readOffset = v; }
    void      ResetReadPointer()           { readOffset = 0; }

    // ---- Read bits (little-endian byte stream, bit-aligned) ----
    bool readBits(uint8_t* output, uint32_t numberOfBits)
    {
        if (readOffset + numberOfBits > numberOfBitsUsed) return false;
        // Byte-aligned fast path (our packets are always byte-aligned)
        if ((readOffset & 7) == 0 && (numberOfBits & 7) == 0)
        {
            uint32_t bytes = numberOfBits >> 3;
            memcpy(output, data + (readOffset >> 3), bytes);
            readOffset += numberOfBits;
            return true;
        }
        // Bit-level general path
        uint32_t bits = numberOfBits;
        while (bits--)
        {
            uint8_t byte = data[readOffset >> 3];
            uint8_t bit  = (byte >> (7 - (readOffset & 7))) & 1;
            output[numberOfBits - bits - 1] |= (bit << (bits & 7));
            ++readOffset;
        }
        return true;
    }

    // ---- Write bits ----
    bool writeBits(const uint8_t* input, uint32_t numberOfBits)
    {
        uint32_t newBits = numberOfBitsUsed + numberOfBits;
        if (newBits > numberOfBitsAllocated)
        {
            uint32_t newBytes = (newBits + 7) >> 3;
            if (copyData)
            {
                data = static_cast<uint8_t*>(realloc(data, newBytes));
                if (!data) return false;
                numberOfBitsAllocated = newBytes << 3;
            }
            else return false;
        }
        // Byte-aligned fast path
        if ((numberOfBitsUsed & 7) == 0 && (numberOfBits & 7) == 0)
        {
            memcpy(data + (numberOfBitsUsed >> 3), input, numberOfBits >> 3);
            numberOfBitsUsed = newBits;
            return true;
        }
        // Bit-level general path
        for (uint32_t i = 0; i < numberOfBits; ++i)
        {
            uint8_t bit = (input[i >> 3] >> (7 - (i & 7))) & 1;
            if (bit)
                data[numberOfBitsUsed >> 3] |=  (0x80 >> (numberOfBitsUsed & 7));
            else
                data[numberOfBitsUsed >> 3] &= ~(0x80 >> (numberOfBitsUsed & 7));
            ++numberOfBitsUsed;
        }
        return true;
    }
};
