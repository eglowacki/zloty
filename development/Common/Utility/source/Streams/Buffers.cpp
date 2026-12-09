#include "Streams/Buffers.h"


yaget::io::MessagingBuffer::~MessagingBuffer() = default;


std::array<yaget::io::MessagingBuffer::PayloadBuffer, 100> yaget::io::MessagingBuffer::mPayloadBufferPool;
