///////////////////////////////////////////////////////////////////////
// Buffers.h
//
//  Copyright 02/23/2018 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      Provides memory buffer data structures used in stream and io operations
//
//
//  #include "Streams/Buffers.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include <fstream>
#include <memory>
#include "YagetCore.h"
#include "App/AppUtilities.h"
#include <array>


namespace yaget::io
{
    // .first - points to data
    // .second - size of data
    struct Buffer : std::pair<std::shared_ptr<uint8_t>, size_t>
    {
        Buffer() = default;
        Buffer(uint8_t* data, size_t size)
            : std::pair<std::shared_ptr<uint8_t>, size_t>(std::shared_ptr<uint8_t>(data), size)
        {}
    };
    // This represents memory with size, but it does not own, thus does not delete/cleanup
    struct BufferView : std::pair<uint8_t*, size_t>
    {
        BufferView() = default;
        BufferView(uint8_t* data, int size)
            : BufferView(data, static_cast<size_t>(size))
        {}
        BufferView(uint8_t* data, size_t size)
            : std::pair<uint8_t*, size_t>(data, size)
        {}
        BufferView(const Buffer& buffer)
            : std::pair<uint8_t*, size_t>(buffer.first.get(), buffer.second)
        {}
    };


    template <typename T>
    constexpr T* cast_data(const Buffer& buffer)
    {
        return reinterpret_cast<T*>(buffer.first.get());
    }


    template <typename T, typename S = size_t>
    constexpr S size_data(const T& buffer)
    {
        return static_cast<S>(buffer.second);
    }


    template <typename T>
    constexpr T* cast_data(const BufferView& buffer)
    {
        return reinterpret_cast<T*>(buffer.first);
    }


    template <typename T>
    constexpr T* cast_data(BufferView& buffer)
    {
        const T* result = cast_data<T>(std::as_const(buffer));
        return const_cast<T*>(result);
    }


    template <typename T>
    constexpr T* cast_data(uint8_t* buffer)
    {
        return reinterpret_cast<T*>(buffer);
    }


    template <typename T>
    constexpr const T* cast_data(const uint8_t* buffer)
    {
        return reinterpret_cast<const T*>(buffer);
    }


    template <typename T>
    constexpr T* cast_data_to_ptr(const Buffer& buffer)
    {
        return (T*)*io::cast_data<ptrdiff_t>(buffer);
    }


    template <typename T>
    constexpr T* cast_data_to_ptr(BufferView& buffer)
    {
        return (T*)*io::cast_data<ptrdiff_t>(buffer);
    }


    inline BufferView cast_to_view(const Buffer& buffer, size_t offset = 0, size_t range = 0)
    {
        YAGET_ASSERT(range == 0, "range for buffer view is not implemented yet!!!");

        return { cast_data<uint8_t>(buffer) + offset, size_data(buffer) - offset };
    }


    inline bool operator==(const Buffer& lhs, const Buffer& rhs)
    {
        return size_data(lhs) == size_data(rhs) && std::memcmp(cast_data<const char>(lhs), cast_data<const char>(rhs), size_data(lhs)) == 0;
    }


    inline bool operator!=(const Buffer& lhs, const Buffer& rhs)
    {
        return !(lhs == rhs);
    }


    //! Helper to create Buffer of size
    inline Buffer CreateBuffer(size_t size)
    {
        Buffer dataBuffer{ new uint8_t[size], size };
        return dataBuffer;
    }


    inline Buffer CreateBuffer(const uint8_t* data, size_t size)
    {
        Buffer dataBuffer = CreateBuffer(size);
        std::memcpy(dataBuffer.first.get(), data, size);
        return dataBuffer;
    }


    template <size_t A = 256>
    inline Buffer CreateAlignBuffer(const uint8_t* data, size_t size)
    {
        Buffer dataBuffer{ new uint8_t[size], size };
        //Buffer dataBuffer = CreateBuffer(size);
        std::memcpy(dataBuffer.first.get(), data, size);
        return dataBuffer;
    }


    inline Buffer ResizeBuffer(const Buffer& buffer, size_t size)
    {
        if (size <= size_data(buffer))
        {
            auto retValue = buffer;
            retValue.second = size;
            return retValue;
        }

        Buffer dataBuffer = CreateBuffer(size);
        std::memcpy(dataBuffer.first.get(), cast_data<const char>(buffer), size_data(buffer));
        return dataBuffer;
    }


    template< typename T>
    Buffer CreateBuffer(const T& dataStruct) { return CreateBuffer(reinterpret_cast<const uint8_t*>(&dataStruct), sizeof(T)); }
    inline Buffer CreateBuffer(const char* data, size_t size) { return CreateBuffer(reinterpret_cast<const uint8_t*>(data), size); }
    inline Buffer CreateBuffer(const std::string& message)
    {
        auto buffer = CreateBuffer(reinterpret_cast<const uint8_t*>(message.c_str()), message.size());
        return buffer;
    }

    //! Helper to clone Buffer and it's content into new object
    inline Buffer CloneBuffer(const Buffer& source)
    {
        Buffer dataBuffer = CreateBuffer(source.first.get(), source.second);
        return dataBuffer;
    }


    //! Helper to copy content from source buffer into destination buffer at a given offset
    inline void CopyBuffer(const BufferView& source, BufferView& destination, size_t offset)
    {
        YAGET_ASSERT(size_data(destination) >= size_data(source), "Destination buffer is smaller than source buffer during copy operation.");
        std::memcpy(cast_data<char>(destination) + offset, cast_data<const char>(source), size_data(source));
    }

    //! Helper to copy content from source buffer into destination buffer at a given offset
    inline Buffer CopyBuffer(const Buffer& source, Buffer& destination, size_t offset)
    {
        const BufferView s = cast_to_view(source);
        BufferView d = cast_to_view(destination);
        CopyBuffer(s, d, offset);
        return destination;
    }


    // setup basic mem buffer with write and (maybe) read pointers
    struct MessagingBuffer
    {
        MessagingBuffer(size_t bufferSize = 0)
            : mBuffer(CreateBuffer(bufferSize))
        {
        }

        MessagingBuffer(const BufferView& bufferView)
            : mBuffer(CreateBuffer(cast_data<const uint8_t>(bufferView),size_data(bufferView) ))
        {
        }

        ~MessagingBuffer();


        bool operator<(const MessagingBuffer& other) const
        {
            return size_data(mBuffer) < size_data(other.mBuffer);
        }


        const char* ReadText(size_t size) const
        {
            auto result = GetPtr<const char>();
            mReadOffset += size;

            return result;
        }

        template <typename T>
        T* GetPtr(size_t offset)
        {
            uint8_t* bufferData = cast_data<uint8_t>(mBuffer);
            bufferData += offset;

            auto result = cast_data<T>(bufferData);
            return result;
        }

        template <typename T>
        const T* GetPtr() const
        {
            return GetPtr<T>(mReadOffset);
        }

        template <typename T>
        T* GetPtr()
        {
            return GetPtr<T>(mReadOffset);
        }

        template <typename T>
        const T* GetPtr(size_t offset) const
        {
            uint8_t* bufferData = cast_data<uint8_t>(mBuffer);
            bufferData += offset;

            auto result = cast_data<T>(bufferData);
            return result;
        }

        template <typename T>
        T* GetNextState()
        {
            auto result = GetPtr<T>(mReadOffset);
            mReadOffset += sizeof(T);

            return result;
        }

        uint8_t* GetNextState(size_t chunkSize)
        {
            auto result = GetPtr<uint8_t>(mReadOffset);
            mReadOffset += chunkSize;

            return result;
        }

        template <typename T>
        const T* GetNextState() const
        {
            auto result = GetPtr<T>(mReadOffset);
            mReadOffset += sizeof(T);

            return result;
        }

        const uint8_t* GetNextState(size_t chunkSize) const
        {
            auto result = GetPtr<uint8_t>(mReadOffset);
            mReadOffset += chunkSize;

            return result;
        }

        void AssureWriteSize(size_t additionalSize)
        {
            const auto currentCapacity = size_data(mBuffer);
            if (mWriteOffset + additionalSize > currentCapacity)
            {
                // standard doubling of required memory allocation
                const size_t nextBufferSize = (currentCapacity * 2) + additionalSize;
                mBuffer = ResizeBuffer(mBuffer, nextBufferSize);
            }
        }


        void WriteDataChunk(const auto* dataChunk, size_t dataSize)
        {
            YAGET_ASSERT(mWriteOffset + dataSize <= io::size_data(mBuffer), "Messaging buffer does not have enough space to write dataChunk out.");

            std::memcpy(cast_data<char>(mBuffer) + mWriteOffset, dataChunk, dataSize);
            mWriteOffset += dataSize;
        }


        void WriteDataChunk(const Buffer& buffer)
        {
            WriteDataChunk(cast_data<const char>(buffer), size_data(buffer));
        }


        void WriteDataChunk(const auto& dataChunk)
        {
            auto dataSize = Serialize(dataChunk, {});
            AssureWriteSize(dataSize);
            YAGET_ASSERT(mWriteOffset + dataSize <= io::size_data(mBuffer), "Messaging buffer does not have enough space to write dataChunk out.");

            mWriteOffset += Serialize(dataChunk, cast_to_view(mBuffer, mWriteOffset));
        }

        void WriteText(const char* textSource, size_t maxTextSize)
        {
            [[maybe_unused]] auto result = strncpy_s(cast_data<char>(mBuffer) + mWriteOffset, maxTextSize, textSource, _TRUNCATE);
            YLOG_CERROR("COMP", result == 0, std::format("Failed to copy text: '{}' into EntityState. Error code is: '{}'", textSource, result).c_str());

            mWriteOffset += maxTextSize;
        }

        // This does not shrink actual memory, but simply set the size of the buffer
        // to where the last write was
        void Shrink()
        {
            mBuffer.second = mWriteOffset;
        }

        void Clear()
        {
            mNumEntities = 0;
            mWriteOffset = 0;
            mReadOffset = 0;
        }

        static MessagingBuffer* Allocate(size_t bufferSize)
        {
            auto it = std::ranges::find_if(mPayloadBufferPool, [bufferSize](const auto& buffer)
            {
                return buffer && size_data(buffer->mBuffer) >= bufferSize;
            });

            if (it != mPayloadBufferPool.end())
            {
                auto result = it->release();
                return result;
            }

            return new MessagingBuffer(bufferSize);
        }


        static void Free(MessagingBuffer* messagingBuffer)
        {
            auto freeSpot = std::ranges::find_if(mPayloadBufferPool, [](const auto& buffer)
            {
                return buffer == nullptr;
            });

            YAGET_ASSERT(freeSpot != mPayloadBufferPool.end(), "Failed to find free spot in payload buffer pool.");

            if (freeSpot != mPayloadBufferPool.end())
            {
                *freeSpot = std::unique_ptr<MessagingBuffer>(messagingBuffer);
                freeSpot->get()->Clear();
            }

            std::ranges::sort(mPayloadBufferPool, [](const auto& lhs, const auto& rhs)
            {
                return lhs && rhs ? size_data(lhs->mBuffer) < size_data(rhs->mBuffer) : lhs != nullptr;
            });
        }


        Buffer mBuffer;
        size_t mWriteOffset = 0;
        mutable size_t mReadOffset = 0;
        // Increment for every entity during frame. Allows us to allocate memory 
        // based on how many entities there were processed during frame
        size_t mNumEntities = 0;

    private:
        using PayloadBuffer = std::unique_ptr<MessagingBuffer>;
        // we can not use size of Buffer as a key, since that could be changed by the client code at any time.
        //static std::set<PayloadBuffer> mPayloadBuffersStorage;
        static std::array<PayloadBuffer, 100> mPayloadBufferPool;
    };

    struct Tag
    {
        std::string mName;          //! user defined name
        Guid mGuid;                 //! unique id for this asset
        std::string mVTSName;       //! Virtual Transport System data tag,  '$(Levels)/Test/Foo1.pak'
        std::string mSectionName;   //! section name that this tag belongs to it

        uint64_t Hash() const
        {
            constexpr std::hash<Guid> hasher;
            return hasher(mGuid);
        }

        bool operator<(const Tag& other) const
        {
            return mGuid < other.mGuid;
        }

        std::string ResolveVTS() const
        {
            return util::ExpendEnv(mVTSName, nullptr);
        }

        auto operator<=>(const Tag&) const = default;

        bool IsValid() const { return mGuid.IsValid(); }
        Tag operator()() const { return *this; }
    };

    using Tags = std::vector<Tag>;

    using CrcValueType = uint32_t;
    using Crcs = std::vector<CrcValueType>;


    namespace mem
    {
        size_t WriteData(char* destination, size_t offset, const auto& dataSource)
        {
            std::memcpy(destination + offset, &dataSource, sizeof(dataSource));
            offset += sizeof(dataSource);
            return offset;
        }


        size_t WriteData(yaget::io::Buffer& buffer, size_t offset, const auto& dataSource)
        {
            return WriteData(yaget::io::cast_data<char>(buffer), offset, dataSource);
        }


        template <typename T>
        const T* ReadData(const char* source, size_t& offset)
        {
            auto value = reinterpret_cast<const T*>(source + offset);
            offset += sizeof(T);  

            return value;
        }


        template <typename T>
        const T* ReadData(const Buffer& buffer, size_t& offset)
        {
            return ReadData<T>(yaget::io::cast_data<const char>(buffer), offset);
        }

    }

}
