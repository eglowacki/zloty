#include "Streams/Buffers.h"


std::array<yaget::io::MessagingBuffer::PayloadBuffer, 100> yaget::io::MessagingBuffer::mPayloadBufferPool;

yaget::io::MessagingBuffer::~MessagingBuffer() = default;
