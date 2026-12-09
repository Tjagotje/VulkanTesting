#include "DrawStage.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <iostream>

#include "Vertex.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/vector_float4.hpp>

#include "memory/Image.hpp"

namespace FluidSim {

DrawStage::DrawStage(const VulkanEngine& vulkan, const Buffer& vertexBuffer, const Buffer& indexBuffer) 
    : RenderStage(vulkan), vertexBuffer(vertexBuffer), indexBuffer(indexBuffer)
{
    createDescriptorSetLayout();
    createPipeline();
    createImages();
}

void DrawStage::record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex) {
    std::cout << "Draw stage!" << std::endl;

    depthImage.transition_layout(
        cmd,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthAttachmentOptimal,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::ImageAspectFlagBits::eDepth
    );

    colorImage.transition_layout(
        cmd,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,
        vk::AccessFlagBits2::eColorAttachmentWrite,
        vk::AccessFlagBits2::eColorAttachmentWrite,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::ImageAspectFlagBits::eColor
    );

    vk::ClearValue  clearColor = vk::ClearColorValue(1.0f, 1.0f, 1.0f, 1.0f);
    vk::ClearValue  clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

    vk::RenderingAttachmentInfo attachmentInfo{
        .imageView          = colorImage.view(),                     
        .imageLayout        = vk::ImageLayout::eColorAttachmentOptimal,
        .resolveMode        = vk::ResolveModeFlagBits::eAverage,
        .resolveImageView   = vulkan.swapChainImageView(imageIndex),
        .resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp             = vk::AttachmentLoadOp::eClear,
        .storeOp            = vk::AttachmentStoreOp::eDontCare,      
        .clearValue         = clearColor
    };

    vk::RenderingAttachmentInfo depthAttachmentInfo = {
        .imageView   = depthImage.view(),
        .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
        .loadOp      = vk::AttachmentLoadOp::eClear,
        .storeOp     = vk::AttachmentStoreOp::eDontCare,
        .clearValue  = clearDepth
    };

    vk::RenderingInfo renderingInfo = {
        .renderArea           = {.offset = {0, 0}, .extent = vulkan.extent()},
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &attachmentInfo,
        .pDepthAttachment     = &depthAttachmentInfo
    };

    cmd.beginRendering(renderingInfo);

    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline);

    auto extent = vulkan.extent();
    auto viewport = vk::Viewport(0.0f,
        static_cast<float>(extent.height),
        static_cast<float>(extent.width),
        -static_cast<float>(extent.height), 0.0f, 1.0f);

    cmd.setViewport(0, viewport);

    cmd.setScissor(0, vk::Rect2D(vk::Offset2D(0,0), extent));

    cmd.bindVertexBuffers(0, vertexBuffer.handle(), {0});

    cmd.bindIndexBuffer(indexBuffer.handle(), 0, vk::IndexType::eUint32);

    glm::mat4 viewProj = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(extent.width) / static_cast<float>(extent.height),
        0.1f, 40.0f
    );
    glm::mat4 view = glm::lookAt(
        glm::vec3(4.0f, 4.0f, 4.0f),
        glm::vec3(0.0f), 
        glm::vec3(0.0f, 0.0f, 1.0f)
    );

    PushData pd = {
        .viewproj = viewProj * view
    };

    cmd.pushConstants<PushData>(
        *pipelineLayout,
        vk::ShaderStageFlagBits::eVertex,
        0,
        pd
    );

    cmd.drawIndexed(4907520, 1, 0, 0, 0);
    
    cmd.endRendering();

}

void DrawStage::resize(vk::Extent2D ext){
    // TODO
}

void DrawStage::createDescriptorSetLayout() {
    vk::DescriptorSetLayoutCreateInfo layoutInfo{};
    descriptorSetLayout = vk::raii::DescriptorSetLayout(vulkan.device(), layoutInfo);
}

void DrawStage::createImages() {
    // Color Image
    auto scFormat = vulkan.swapChainFormat().format;
    auto scExtent = vulkan.extent();

    std::cerr << "format=" << vk::to_string(scFormat)
          << " extent=" << scExtent.width << "x" << scExtent.height << "\n";

    vk::ImageCreateInfo imageInfo{
        .imageType = vk::ImageType::e2D,
        .format = scFormat,
        .extent = {scExtent.width, scExtent.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = vk::SampleCountFlagBits::e4,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eColorAttachment,
        .sharingMode = vk::SharingMode::eExclusive,
        .initialLayout = vk::ImageLayout::eUndefined
    };
    
    vk::ImageViewCreateInfo viewInfo{
        .viewType       = vk::ImageViewType::e2D,
        .format         = scFormat,
        .subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount =1, .layerCount = 1}
    };

    colorImage = Image(
        &vulkan.allocator(),
        vulkan.device(),
        imageInfo,
        viewInfo
    );

    std::cout << "Got color Image!" << std::endl;

    imageInfo.format = vk::Format::eD32Sfloat;
    imageInfo.usage       = vk::ImageUsageFlagBits::eDepthStencilAttachment;
    
    viewInfo.format = vk::Format::eD32Sfloat;
    viewInfo.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eDepth;

    depthImage = Image(&vulkan.allocator(), vulkan.device(), imageInfo, viewInfo);

    std::cout << "Got depth Image!" << std::endl;
}

void DrawStage::createPipeline() {
    // Shaders
    vk::raii::ShaderModule shaderModule = readShader(
        vulkan.device(),
        "shaders/slang.spv"
    );

    vk::PipelineShaderStageCreateInfo shaderStages[] = {
        {
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = shaderModule,
            .pName = "vertMain"
        },
        {
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = shaderModule,
            .pName = "fragMain"
        }
    };

    // Dynamical viewport & scissor (and more??)
    std::vector<vk::DynamicState> dynamicStates = {
        vk::DynamicState::eViewport, vk::DynamicState::eScissor
    };
    vk::PipelineDynamicStateCreateInfo dynamicState{
        .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
        .pDynamicStates = dynamicStates.data()
    };

    // Input data
    auto bindingDescription = Vertex::getBindingDescription();
    auto attributeDescriptions = Vertex::getAttributeDescriptions();
    vk::PipelineVertexInputStateCreateInfo vertexInputInfo{
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &bindingDescription,
        .vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
        .pVertexAttributeDescriptions = attributeDescriptions.data()
    };

    // assemble topology
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
        .topology = vk::PrimitiveTopology::eTriangleList
    };
    vk::PipelineViewportStateCreateInfo viewportState{
        .viewportCount = 1,
        .scissorCount = 1
    };

    // rasterization
    vk::PipelineRasterizationStateCreateInfo rasterizer{
        .depthClampEnable        = vk::False,
        .rasterizerDiscardEnable = vk::False,
        .polygonMode             = vk::PolygonMode::eFill,
        .cullMode                = vk::CullModeFlagBits::eNone,
        .frontFace               = vk::FrontFace::eCounterClockwise,
        .depthBiasEnable         = vk::False,
        .lineWidth               = 1.0f
    };

    // Multisampling turned OFF
    vk::PipelineMultisampleStateCreateInfo multisampling{
        .rasterizationSamples = vk::SampleCountFlagBits::e4,
        .sampleShadingEnable = vk::False,
        .minSampleShading = 0.0f
    };

    // No color blending
    vk::PipelineColorBlendAttachmentState blendAttachment{
        .blendEnable    = vk::False,
        .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
                        vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA,
    };

    vk::PipelineColorBlendStateCreateInfo colorBlend{
        .logicOpEnable   = vk::False,
        .attachmentCount = 1,
        .pAttachments    = &blendAttachment,
    };

    // pusconstants & layout
    vk::PushConstantRange pushRange{
        .stageFlags = vk::ShaderStageFlagBits::eVertex,
        .offset     = 0,
        .size       = sizeof(PushData)
    };

    vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
        .setLayoutCount         = 1,
        .pSetLayouts            = &*descriptorSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushRange
    };
    pipelineLayout = vk::raii::PipelineLayout(vulkan.device(), pipelineLayoutInfo);

    // depthstencil

    vk::PipelineDepthStencilStateCreateInfo depthStencil{
        .depthTestEnable       = vk::True,
        .depthWriteEnable      = vk::True,
        .depthCompareOp        = vk::CompareOp::eLess,
        .depthBoundsTestEnable = vk::False,
        .stencilTestEnable     = vk::False
    };


    auto format = vulkan.swapChainFormat().format;

    // pipelinecreateinfo, rendercreateinfo
    vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
        {
            .stageCount          = 2,
            .pStages             = shaderStages,
            .pVertexInputState   = &vertexInputInfo,
            .pInputAssemblyState = &inputAssembly,
            .pViewportState      = &viewportState,
            .pRasterizationState = &rasterizer,
            .pMultisampleState   = &multisampling,
            .pDepthStencilState  = &depthStencil,
            .pColorBlendState    = &colorBlend,
            .pDynamicState       = &dynamicState,
            .layout              = pipelineLayout,
            .renderPass          = nullptr
        },
        {
            .colorAttachmentCount = 1,
            .pColorAttachmentFormats = &format,
            .depthAttachmentFormat = vk::Format::eD32Sfloat,
        }
    };

    pipeline = vk::raii::Pipeline(
        vulkan.device(),
        nullptr,
        pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>()
    );    

}



}