#include "vkPainter.h"
#include <QFile>
#include <QVulkanFunctions>
#include "vkwindow.h"


vkPainter::vkPainter(vkWindow *window,FieldModel& fieldModel)
    : m_window(window),m_fieldModel(fieldModel)
{
}


VkShaderModule vkPainter::createShaderModule(const QString &resourcePath)
{
    QFile file(resourcePath);   
    if (!file.open(QIODevice::ReadOnly)) {
        qFatal("Failed to open shader resource: %s", qPrintable(resourcePath));
    }
    QByteArray blob = file.readAll();

    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = blob.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(blob.constData());

    VkShaderModule shaderModule;
    m_devFuncs->vkCreateShaderModule(m_window->device(), &createInfo, nullptr, &shaderModule);
    return shaderModule;
}
uint32_t vkPainter::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
{
    VkPhysicalDeviceMemoryProperties memProperties;
    m_window->vulkanInstance()->functions()->vkGetPhysicalDeviceMemoryProperties(
        m_window->physicalDevice(), &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    qFatal("Failed to find suitable memory type");
}
void vkPainter::createBuffer(const void *data, VkDeviceSize size, VkBufferUsageFlags usage,
                              VkBuffer &buffer, VkDeviceMemory &memory)
{
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult res = m_devFuncs->vkCreateBuffer(m_window->device(), &bufferInfo, nullptr, &buffer);
    if (res != VK_SUCCESS) qFatal("vkCreateBuffer failed: %d (size=%llu, usage=%d)", res, size, usage);

    VkMemoryRequirements memRequirements;
    m_devFuncs->vkGetBufferMemoryRequirements(m_window->device(), buffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    res = m_devFuncs->vkAllocateMemory(m_window->device(), &allocInfo, nullptr, &memory);
    if (res != VK_SUCCESS) qFatal("vkAllocateMemory failed: %d (size=%llu)", res, memRequirements.size);

    res = m_devFuncs->vkBindBufferMemory(m_window->device(), buffer, memory, 0);
    if (res != VK_SUCCESS) qFatal("vkBindBufferMemory failed: %d", res);

    void *mapped;
    res = m_devFuncs->vkMapMemory(m_window->device(), memory, 0, size, 0, &mapped);
    if (res != VK_SUCCESS) qFatal("vkMapMemory failed: %d", res);
    memcpy(mapped, data, size);
    m_devFuncs->vkUnmapMemory(m_window->device(), memory);
}
QVector3D vkPainter::modelToScene(const QVector3D& modelCoord){
    QPointF planeCenter=m_fieldModel.getCenter();
    QPointF planeSize=m_fieldModel.getSize();
    float vMin,vMax;m_fieldModel.top().minMaxValues(vMin,vMax);
    return QVector3D((modelCoord.x()-planeCenter.x())*2/planeSize.x(),(modelCoord.z()-vMin)/(vMax-vMin)-1,(modelCoord.y()-planeCenter.y())*2/planeSize.y());
}

void vkPainter::createMeshBuffers()
{
    int nx = m_fieldModel.top().nx();
    int ny = m_fieldModel.top().ny();
    std::vector<float> vertices;
    vertices.reserve(nx * ny * 3);
    int index = 0;
    for (int j = 0; j < ny; ++j) {
        float y = j * m_fieldModel.top().space().y();
        for (int i = 0; i < nx; ++i) {
            QVector3D modelPoint(i*m_fieldModel.top().space().x(),y,m_fieldModel.top().values(index)) ;
            QVector3D scenePoint=modelToScene(modelPoint);
            vertices.push_back(scenePoint.x());vertices.push_back(scenePoint.y());vertices.push_back(scenePoint.z());
            ++index;
        }
    }

    std::vector<uint32_t> indices;
    indices.reserve(nx * ny * 3);
    const uint32_t RESTART_INDEX = 0xFFFFFFFF;
    for (int j = 0; j < ny - 1; ++j) {
        for (int i = 0; i < nx; ++i) {
            indices.push_back(i + j * nx);
            indices.push_back(i + (j + 1) * nx);
        }
        indices.push_back(RESTART_INDEX);   // с primitive restart — проще, без degenerate-логики
    }
    qDebug() << "nx:" << nx << "ny:" << ny << "vertices:" << vertices.size() << "indices:" << indices.size();

    m_indexCount = static_cast<uint32_t>(indices.size());

    createBuffer(vertices.data(), vertices.size() * sizeof(float),
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, m_vertexBuffer, m_vertexBufferMemory);

    createBuffer(indices.data(), indices.size() * sizeof(uint32_t),
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT, m_indexBuffer, m_indexBufferMemory);
}
void vkPainter::createVertexBuffer()
{
    float vertices[] = {
         0.0f, -0.5f, 0.0f,
         0.5f,  0.5f, 0.0f,
        -0.5f,  0.5f, 0.0f,
    };
    VkDeviceSize bufferSize = sizeof(vertices);

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = bufferSize;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    m_devFuncs->vkCreateBuffer(m_window->device(), &bufferInfo, nullptr, &m_vertexBuffer);

    VkMemoryRequirements memRequirements;
    m_devFuncs->vkGetBufferMemoryRequirements(m_window->device(), m_vertexBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    m_devFuncs->vkAllocateMemory(m_window->device(), &allocInfo, nullptr, &m_vertexBufferMemory);
    m_devFuncs->vkBindBufferMemory(m_window->device(), m_vertexBuffer, m_vertexBufferMemory, 0);

    void *data;
    m_devFuncs->vkMapMemory(m_window->device(), m_vertexBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, vertices, bufferSize);
    m_devFuncs->vkUnmapMemory(m_window->device(), m_vertexBufferMemory);
}
void vkPainter::createUniformBuffer()
{
    VkDeviceSize bufferSize = sizeof(QMatrix4x4);

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = bufferSize;
    bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    m_devFuncs->vkCreateBuffer(m_window->device(), &bufferInfo, nullptr, &m_uniformBuffer);

    VkMemoryRequirements memRequirements;
    m_devFuncs->vkGetBufferMemoryRequirements(m_window->device(), m_uniformBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    m_devFuncs->vkAllocateMemory(m_window->device(), &allocInfo, nullptr, &m_uniformBufferMemory);
    m_devFuncs->vkBindBufferMemory(m_window->device(), m_uniformBuffer, m_uniformBufferMemory, 0);
}
void vkPainter::createDescriptorSetLayout()
{
    VkDescriptorSetLayoutBinding uboLayoutBinding{};
    uboLayoutBinding.binding = 0;  
    uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    uboLayoutBinding.descriptorCount = 1;
    uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &uboLayoutBinding;

    m_devFuncs->vkCreateDescriptorSetLayout(m_window->device(), &layoutInfo, nullptr, &m_descriptorSetLayout);
}
void vkPainter::createDescriptorPool()
{
    VkDescriptorPoolSize poolSize{};
    poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = 1;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = 1;

    m_devFuncs->vkCreateDescriptorPool(m_window->device(), &poolInfo, nullptr, &m_descriptorPool);
}

void vkPainter::createDescriptorSet()
{
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = m_descriptorPool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &m_descriptorSetLayout;

    m_devFuncs->vkAllocateDescriptorSets(m_window->device(), &allocInfo, &m_descriptorSet);

    VkDescriptorBufferInfo bufferInfo{};
    bufferInfo.buffer = m_uniformBuffer;
    bufferInfo.offset = 0;
    bufferInfo.range = sizeof(QMatrix4x4);

    VkWriteDescriptorSet descriptorWrite{};
    descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptorWrite.dstSet = m_descriptorSet;
    descriptorWrite.dstBinding = 0;
    descriptorWrite.dstArrayElement = 0;
    descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptorWrite.descriptorCount = 1;
    descriptorWrite.pBufferInfo = &bufferInfo;

    m_devFuncs->vkUpdateDescriptorSets(m_window->device(), 1, &descriptorWrite, 0, nullptr);
}
void vkPainter::createPipeline()
{
    VkShaderModule vertShader = createShaderModule(":/shaders/vulkan/triangle.vert.spv");
    VkShaderModule fragShader = createShaderModule(":/shaders/vulkan/triangle.frag.spv");
//    VkShaderModule vertShader = createShaderModule("D:/MF/QTW_test/build/windows-llvm-local/shaders/triangle.vert.spv");
//    VkShaderModule fragShader = createShaderModule("D:/MF/QTW_test/build/windows-llvm-local/shaders/triangle.frag.spv");
    VkPipelineShaderStageCreateInfo vertStageInfo{};
    vertStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertStageInfo.module = vertShader;
    vertStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragStageInfo{};
    fragStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStageInfo.module = fragShader;
    fragStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertStageInfo, fragStageInfo };

    // Описание вершинных данных — аналог glVertexAttribPointer
    VkVertexInputBindingDescription bindingDesc{};
    bindingDesc.binding = 0;
    bindingDesc.stride = 3 * sizeof(float);
    bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attributeDesc{};
    attributeDesc.binding = 0;
    attributeDesc.location = 0;
    attributeDesc.format = VK_FORMAT_R32G32B32_SFLOAT;
    attributeDesc.offset = 0;

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDesc;
    vertexInputInfo.vertexAttributeDescriptionCount = 1;
    vertexInputInfo.pVertexAttributeDescriptions = &attributeDesc;

//    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
//    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
//    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    inputAssembly.primitiveRestartEnable = VK_TRUE;

    // Viewport/scissor — динамические, зададим при записи command buffer
    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &m_descriptorSetLayout;

    m_devFuncs->vkCreatePipelineLayout(m_window->device(), &pipelineLayoutInfo, nullptr, &m_pipelineLayout);

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = m_pipelineLayout;
    pipelineInfo.renderPass = m_window->defaultRenderPass();
    pipelineInfo.subpass = 0;

    VkResult result = m_devFuncs->vkCreateGraphicsPipelines(m_window->device(), VK_NULL_HANDLE, 1,
        &pipelineInfo, nullptr, &m_pipeline);
    if (result != VK_SUCCESS) {
        qFatal("Failed to create graphics pipeline, error: %d", result);
    }

    m_devFuncs->vkDestroyShaderModule(m_window->device(), vertShader, nullptr);
    m_devFuncs->vkDestroyShaderModule(m_window->device(), fragShader, nullptr);
}
void vkPainter::initResources()
{
    m_devFuncs = m_window->vulkanInstance()->deviceFunctions(m_window->device());

    createMeshBuffers(); 
    //createVertexBuffer();
    createUniformBuffer();
    createDescriptorSetLayout();
    createDescriptorPool();
    createDescriptorSet();
    createPipeline();

    m_view.setToIdentity();
    m_view.lookAt(QVector3D(0, 0, 3), QVector3D(0, 0, 0), QVector3D(0, 1, 0));
    m_model.setToIdentity();
}
void vkPainter::initSwapChainResources()
{
    const QSize sz = m_window->swapChainImageSize();
    m_projection.setToIdentity();
    m_projection.perspective(45.0f, float(sz.width()) / float(sz.height() ? sz.height() : 1), 0.1f, 100.0f);
}
void vkPainter::startNextFrame()
{
    QVector3D camPos(
        m_window->camDistance * cos(qDegreesToRadians(m_window->camVertAngle)) * sin(qDegreesToRadians(m_window->camHorizAngle)),
        m_window->camDistance * sin(qDegreesToRadians(m_window->camVertAngle)),
        m_window->camDistance * cos(qDegreesToRadians(m_window->camVertAngle)) * cos(qDegreesToRadians(m_window->camHorizAngle))
    );
    m_view.setToIdentity();
    m_view.lookAt(camPos, QVector3D(0, 0, 0), QVector3D(0, 1, 0));

    QMatrix4x4 mvp = m_projection * m_view * m_model;
    void *data;
    m_devFuncs->vkMapMemory(m_window->device(), m_uniformBufferMemory, 0, sizeof(QMatrix4x4), 0, &data);
    memcpy(data, mvp.constData(), sizeof(QMatrix4x4));
    m_devFuncs->vkUnmapMemory(m_window->device(), m_uniformBufferMemory);

    VkClearColorValue clearColor = {{ 0.1f, 0.1f, 0.1f, 1.0f }};
    VkClearDepthStencilValue clearDS = { 1.0f, 0 };
    VkClearValue clearValues[2];
    memset(clearValues, 0, sizeof(clearValues));
    clearValues[0].color = clearColor;
    clearValues[1].depthStencil = clearDS;

    VkRenderPassBeginInfo rpBeginInfo{};
    rpBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpBeginInfo.renderPass = m_window->defaultRenderPass();
    rpBeginInfo.framebuffer = m_window->currentFramebuffer();
    const QSize sz = m_window->swapChainImageSize();
    rpBeginInfo.renderArea.extent.width = sz.width();
    rpBeginInfo.renderArea.extent.height = sz.height();
    rpBeginInfo.clearValueCount = 2;
    rpBeginInfo.pClearValues = clearValues;

    VkCommandBuffer cmdBuf = m_window->currentCommandBuffer();
    m_devFuncs->vkCmdBeginRenderPass(cmdBuf, &rpBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

    m_devFuncs->vkCmdBindPipeline(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

    VkViewport viewport{ 0, 0, float(sz.width()), float(sz.height()), 0.0f, 1.0f };
    m_devFuncs->vkCmdSetViewport(cmdBuf, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, { uint32_t(sz.width()), uint32_t(sz.height()) } };
    m_devFuncs->vkCmdSetScissor(cmdBuf, 0, 1, &scissor);

    m_devFuncs->vkCmdBindDescriptorSets(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_pipelineLayout, 0, 1, &m_descriptorSet, 0, nullptr);

    VkDeviceSize offset = 0;
    m_devFuncs->vkCmdBindVertexBuffers(cmdBuf, 0, 1, &m_vertexBuffer, &offset);
    m_devFuncs->vkCmdBindIndexBuffer(cmdBuf, m_indexBuffer, 0, VK_INDEX_TYPE_UINT32);
    m_devFuncs->vkCmdDrawIndexed(cmdBuf, m_indexCount, 1, 0, 0, 0);
    
//    VkDeviceSize offset = 0;
//    m_devFuncs->vkCmdBindVertexBuffers(cmdBuf, 0, 1, &m_vertexBuffer, &offset);
//    m_devFuncs->vkCmdDraw(cmdBuf, 3, 1, 0, 0);

    m_devFuncs->vkCmdEndRenderPass(cmdBuf);

    m_window->frameReady();
    m_window->requestUpdate();
}
void vkPainter::releaseResources()
{
    VkDevice dev = m_window->device();
    m_devFuncs->vkDestroyPipeline(dev, m_pipeline, nullptr);
    m_devFuncs->vkDestroyPipelineLayout(dev, m_pipelineLayout, nullptr);
    m_devFuncs->vkDestroyDescriptorPool(dev, m_descriptorPool, nullptr);
    m_devFuncs->vkDestroyDescriptorSetLayout(dev, m_descriptorSetLayout, nullptr);
    m_devFuncs->vkDestroyBuffer(dev, m_uniformBuffer, nullptr);
    m_devFuncs->vkFreeMemory(dev, m_uniformBufferMemory, nullptr);
    m_devFuncs->vkDestroyBuffer(dev, m_indexBuffer, nullptr);
    m_devFuncs->vkFreeMemory(dev, m_indexBufferMemory, nullptr);
    m_devFuncs->vkDestroyBuffer(dev, m_vertexBuffer, nullptr);
    m_devFuncs->vkFreeMemory(dev, m_vertexBufferMemory, nullptr);
}
void vkPainter::releaseSwapChainResources()
{
}