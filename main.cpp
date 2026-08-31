#include <QApplication>
#include "viewport.h"
#include"vkwindow.h"
int main(int argc,char** argv){
    QApplication app(argc, argv);
    QVulkanInstance inst;
    inst.setLayers({ "VK_LAYER_KHRONOS_validation" });
    if (!inst.create()) {
        qFatal("Failed to create Vulkan instance: %d", inst.errorCode());
    }

    vkWindow *vulkanWindow = new vkWindow();
    vulkanWindow->setVulkanInstance(&inst);

    QWidget *container = QWidget::createWindowContainer(vulkanWindow);
    container->resize(800, 600);
    container->setWindowTitle("Vulkan path — QTW3D");
    container->show();
    ViewPort window3D;
    window3D.show();
    return app.exec();
}
