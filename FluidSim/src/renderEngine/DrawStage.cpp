#include "DrawStage.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <iostream>

#include "vulkanEngine/VulkanEngine.hpp"

#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/vector_float4.hpp>

#include "memory/Image.hpp"

namespace FluidSim {

DrawStage::DrawStage(
    const VulkanEngine& vulkan,
    const std::vector<Buffer>& spherePos,
    const std::vector<Buffer>& sphereVel,
    uint32_t sphere_count
) : RenderStage(vulkan), spherePos(spherePos), sphereVel(sphereVel), sphere_count(sphere_count)
{
    createDescriptorSetLayout();
    createPipeline();
    createImages();
}

void DrawStage::record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex, uint32_t frameIndex) {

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

    vk::ClearValue  clearColor = vk::ClearColorValue(1.0f, 1.0f, 1.0f, 1.0f);
    vk::ClearValue  clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

    vk::RenderingAttachmentInfo attachmentInfo{
        .imageView          = vulkan.swapChainImageView(imageIndex),                     
        .imageLayout        = vk::ImageLayout::eColorAttachmentOptimal,
        //.resolveMode        = vk::ResolveModeFlagBits::eAverage,
        //.resolveImageView   = vulkan.swapChainImageView(imageIndex),
        //.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp             = vk::AttachmentLoadOp::eClear,
        .storeOp            = vk::AttachmentStoreOp::eStore,      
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

    glm::mat4 proj = glm::perspective(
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
        .view = view,
        .proj = proj,
        .spherePos = spherePos[frameIndex].address(vulkan.device()),
        .sphereVel = sphereVel[frameIndex].address(vulkan.device())
    };

    cmd.pushConstants<PushData>(
        *pipelineLayout,
        vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
        0,
        pd
    );

    cmd.draw(4, sphere_count, 0, 0);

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
        .format = vk::Format::eD32Sfloat,
        .extent = {scExtent.width, scExtent.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
        .sharingMode = vk::SharingMode::eExclusive,
        .initialLayout = vk::ImageLayout::eUndefined
    };
    
    vk::ImageViewCreateInfo viewInfo{
        .viewType       = vk::ImageViewType::e2D,
        .format         = vk::Format::eD32Sfloat,
        .subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eDepth, .levelCount =1, .layerCount = 1}
    };

    depthImage = Image(&vulkan.allocator(), vulkan.device(), imageInfo, viewInfo);

    std::cout << "Got depth Image!" << std::endl;
}

void DrawStage::createPipeline() {
    // Shaders
    vk::raii::ShaderModule shaderModule = readShader(
        vulkan.device(),
        "src/shaders/sphereShader.spv"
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
    vk::PipelineViewportStateCreateInfo viewportState{
        .viewportCount = 1,
        .scissorCount = 1
    };


    // No vertexInputInfo !! We generate quads in-shader.
    vk::PipelineVertexInputStateCreateInfo vertexInputInfo{};
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
        .topology = vk::PrimitiveTopology::eTriangleStrip,
        .primitiveRestartEnable = vk::False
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

    // Multisampling turned On
    vk::PipelineMultisampleStateCreateInfo multisampling{
        .rasterizationSamples = vk::SampleCountFlagBits::e1,
        .sampleShadingEnable = vk::False,
        .alphaToCoverageEnable = vk::False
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
        .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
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