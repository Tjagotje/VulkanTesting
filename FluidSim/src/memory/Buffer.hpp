#pragma once

#include "Allocator.hpp"

namespace FluidSim {

enum class BufferType {
    Auto,
    Device,
    Staging,
    Storage
};

class Buffer {
public:
    Buffer() = default;
    Buffer(
        const Allocator* allocator,
        vk::DeviceSize size,
        vk::BufferUsageFlags usage,
        BufferType type);
    ~Buffer() {
        destroy();
    };

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&& o) noexcept {
        swap(o);
    };
    Buffer& operator=(Buffer&& o) noexcept {
        if (this != &o) { destroy(); swap(o); };
        return *this;
    };

    vk::Buffer     handle()  const { return mBuffer; } 
    void*          mapped()  const { return mMapped; }
    vk::DeviceSize size()    const { return mSize; }
    vk::DeviceAddress address(vk::Device device) const {
        return device.getBufferAddress({.buffer = mBuffer});
    };

    void copyMemory(const void* data, vk::DeviceSize size);
    void copyMemoryStaged(
        const void* data,
        vk::DeviceSize size,
        const vk::raii::CommandPool& pool,
        const vk::raii::Device& device,
        const vk::raii::Queue& queue
    );

private:
    void destroy();
    void swap(Buffer& o) noexcept;

    const Allocator*  mAllocator  = nullptr;
    VmaAllocation_T* mAllocation = nullptr;
    vk::Buffer       mBuffer;
    void*            mMapped     = nullptr;
    vk::DeviceSize   mSize       = 0;
};

}