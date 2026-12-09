#pragma once

#include "Allocator.hpp"
#include "Buffer.hpp"

struct VmaAllocator_T;    // forward declarations: avoids including the huge VMA header here
struct VmaAllocation_T;
struct VmaAllocatorCreateInfo;
struct VmaAllocationCreateInfo;

namespace FluidSim {

class Image {
public:
    Image() = default;
    Image(
        const Allocator* allocator,
        const vk::raii::Device& device,
        vk::ImageCreateInfo imageInfo,
        vk::ImageViewCreateInfo viewInfo
    );
    ~Image() {
        destroy();
    };

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    Image(Image&& o) noexcept {
        swap(o);
    };
    Image& operator=(Image&& o) noexcept {
        if (this != &o) { destroy(); swap(o); };
        return *this;
    };

    vk::Image *    pointer() { return &mImg; }
    vk::Image      handle()  const { return mImg; } 
    vk::ImageView  view()   { return mImgView; }
    void*          mapped()  const { return mMapped; }
    vk::Extent2D   extent2D() const {
        return {mExtent.width, mExtent.height};
    };

    void copyMemoryStaged(
        const void *data,
        vk::DeviceSize size,
        const vk::raii::CommandPool& pool,
        const vk::raii::Device& device,
        const vk::raii::Queue& queue
    );

    Buffer copyMemoryStaged(
        const void *data,
        vk::DeviceSize size,
        const vk::raii::CommandBuffer& commandBuffer
    );

    void transition_layout(
        vk::raii::CommandBuffer& commandBuffer,
        vk::ImageLayout          old_layout,
        vk::ImageLayout          new_layout,
        vk::AccessFlags2         src_access_mask,
        vk::AccessFlags2         dst_access_mask,
        vk::PipelineStageFlags2  src_stage_mask,
        vk::PipelineStageFlags2  dst_stage_mask,
        vk::ImageAspectFlags     aspect_flags
    );

    void init_layout(
        vk::raii::CommandBuffer& commandBuffer,
        vk::ImageLayout          new_layout,
        vk::AccessFlags2         dst_access_mask,
        vk::PipelineStageFlags2  dst_stage_mask,
        vk::ImageAspectFlags     aspect_flags
    );

    void gen_mipmaps(
        vk::raii::CommandBuffer& commandBuffer,
        vk::ImageLayout          final_layout
    );

private:
    void destroy();
    void swap(Image& o) noexcept;

    const Allocator*          mAllocator  = nullptr;
    VmaAllocation_T*    mAllocation = nullptr;
    vk::Image           mImg;
    vk::raii::ImageView mImgView    = nullptr; 
    void*               mMapped     = nullptr;
    vk::Extent3D        mExtent;
    uint32_t            mLevelCount;
};

}