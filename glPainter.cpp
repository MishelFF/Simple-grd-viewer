#define _USE_MATH_DEFINES
#include <cmath>
#include <QDebug>
#include <QOpenGLFunctions>
#include <QMouseEvent>
#include <QWheelEvent>
#include "glPainter.h"


GlPainter::GlPainter(QWidget *parent,FieldModel& fieldModel): QOpenGLWidget(parent),m_fieldModel(fieldModel)
{
    
}
GlPainter::~GlPainter()
{
    makeCurrent();
    m_meshes.clear();    
    delete m_program;
    doneCurrent();    
}
QVector3D GlPainter::modelToScene(const QVector3D& modelCoord){
    QPointF planeCenter=m_fieldModel.getCenter();
    QPointF planeSize=m_fieldModel.getSize();
    float vMin,vMax;m_fieldModel.top().minMaxValues(vMin,vMax);
    return QVector3D((modelCoord.x()-planeCenter.x())*2/planeSize.x(),(modelCoord.z()-vMin)*0.3/(vMax-vMin)-0.5,(modelCoord.y()-planeCenter.y())*2/planeSize.y());
}

void GlPainter::prepareScene(){
     m_meshes.clear();
    auto topMesh=std::make_unique<MeshData>();
    prepareGrd(m_fieldModel.top(),m_fieldModel.parameter(), *topMesh);
    m_meshes.push_back(std::move(topMesh));
    auto bottomMesh=std::make_unique<MeshData>();
    prepareGrd(m_fieldModel.bottom(),m_fieldModel.parameter(), *bottomMesh);
    m_meshes.push_back(std::move(bottomMesh));
    for (int i=0;i<4;i++){
        auto sideMesh=std::make_unique<MeshData>();
        preparSides(i,*sideMesh);
        m_meshes.push_back(std::move(sideMesh));
    }
}
void GlPainter::prepareGrd(const GrdSurface& surf,const GrdSurface& param, MeshData& mesh){
    int nx=surf.nx();
    int ny=surf.ny();
    int topSize=nx*ny;
    std::vector<float> vertices;
    vertices.reserve(topSize*4);
    float minParam,maxParam;
    param.minMaxValues(minParam,maxParam);
    int index=0;
    for (int j=0; j<ny;++j){
        float y=j*surf.space().y();
        for (int i=0; i<nx;++i){
            QVector3D modelPoint(i*surf.space().x(),y,surf.values(index)) ;
            QVector3D scenePoint=modelToScene(modelPoint);
            float paramVal=(param.values(index)-minParam)/(maxParam-minParam)-0.5;
            vertices.push_back(scenePoint.x());vertices.push_back(scenePoint.y());vertices.push_back(scenePoint.z());vertices.push_back(paramVal);
            ++index;
        }
    }
    std::vector<unsigned int> indices;
    indices.reserve(topSize*3);
    for (int j = 0; j<ny-1; ++j) {
       for (int i=0; i<nx; ++i) {
            indices.push_back(i+j*nx);
            indices.push_back(i+(j+1)*nx);
        }
        if (j < ny - 2) {
            indices.push_back((nx-1) + (j+1)*nx);
            indices.push_back((j+1)*nx);
        }
    }
    mesh.vArray.create();
    mesh.vArray.bind();
    mesh.vbo.create();
    mesh.vbo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    mesh.vbo.bind();
    mesh.vbo.allocate(vertices.data(),vertices.size()*sizeof (float));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(3* sizeof(float)));
    glEnableVertexAttribArray(1);

    mesh.ibo.create();
    mesh.ibo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    mesh.ibo.bind();
    mesh.ibo.allocate(indices.data(), indices.size() * sizeof(unsigned int));
    mesh.indexCount = indices.size();
    mesh.vArray.release();
}
void GlPainter::preparSides(int side, MeshData& mesh){
    int nx=m_fieldModel.top().nx();
    int ny=m_fieldModel.top().ny();
    int n;
    if (side==0||side==2)n=nx; else n=ny;
    std::vector<float> vertices;
    vertices.reserve(8*n);
    for (int i=0;i<n;i++){
        for (int j=0;j<2;j++){
            GrdSurface* surf;
            if(j==0)surf=&m_fieldModel.top();
            else surf=&m_fieldModel.bottom();
            float x,y,z;
            switch (side){
                case 0:x=i*surf->space().x();y=0;z=surf->values(i);break;
                case 1:x=0;y=i*surf->space().y();z=surf->values(i*nx);break;
                case 2:x=i*surf->space().x();y=(ny-1)*surf->space().y();z=surf->values(i+(ny-1)*nx);break;
                case 3:x=(nx-1)*surf->space().x();y=i*surf->space().y();z=surf->values(i*nx+nx-1);
            }
            QVector3D modelPoint(x,y,z);
            QVector3D scenePoint=modelToScene(modelPoint);
            vertices.push_back(scenePoint.x());vertices.push_back(scenePoint.y());vertices.push_back(scenePoint.z());vertices.push_back(0);
        }
    }
    std::vector<unsigned int> indices;
    indices.reserve(n*2);
    for(int i=0;i<n;i++){
        indices.push_back(i*2);
        indices.push_back(i*2+1);
    }
    mesh.vArray.create();
    mesh.vArray.bind();
    mesh.vbo.create();
    mesh.vbo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    mesh.vbo.bind();
    mesh.vbo.allocate(vertices.data(),vertices.size()*sizeof (float));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
//    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(3* sizeof(float)));
//    glEnableVertexAttribArray(1);
    mesh.ibo.create();
    mesh.ibo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    mesh.ibo.bind();
    mesh.ibo.allocate(indices.data(), indices.size() * sizeof(unsigned int));
    mesh.indexCount = indices.size();
    mesh.vArray.release();
};

void GlPainter::initializeGL(){
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    m_program = new QOpenGLShaderProgram(this);
    m_program->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/shaders/mesh_vertex.glsl");
    m_program->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/shaders/mesh_fragment.glsl");
    if (!m_program->link()) {
        qDebug() << "Shader link error:" << m_program->log();
    }
    prepareScene();
    m_model.setToIdentity();
    setCam();    
    //m_model.rotate(m_rAngle, QVector3D(0.3f, 1.0f, 0.2f).normalized());

}
void GlPainter::resizeGL(int w, int h) {
    m_projection.setToIdentity();
    m_projection.perspective(45.0f, float(w)/float(h ? h : 1), 0.1f, 100.0f);
}
void GlPainter::paintGL(){
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_program->bind();
    QMatrix4x4 mvp = m_projection * m_view * m_model;
    m_program->setUniformValue("mvp", mvp);
    m_program->setUniformValue("minVal",-0.5f);
    m_program->setUniformValue("maxVal",0.5f);
    m_program->setUniformValue("levelCount",20);
    for(auto& mesh:m_meshes){
        mesh->vArray.bind();
        mesh->ibo.bind();
        glDrawElements(GL_TRIANGLE_STRIP, mesh->indexCount, GL_UNSIGNED_INT, nullptr);
        mesh->vArray.release();
    }
    m_program->release();
}
void GlPainter::setCam(){
    QVector3D camPos(
        m_camDistance * cos(qDegreesToRadians(m_camVertAngle)) * sin(qDegreesToRadians(m_camHorizAngle)),
        m_camDistance * sin(qDegreesToRadians(m_camVertAngle)),
        m_camDistance * cos(qDegreesToRadians(m_camVertAngle)) * cos(qDegreesToRadians(m_camHorizAngle))
    );
    m_view.setToIdentity();
    m_view.lookAt( camPos, QVector3D(0,0,0), QVector3D(0,1,0));
}

void GlPainter::mousePressEvent(QMouseEvent *event)
{
    m_lastMousePos = event->pos();
}

void GlPainter::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        QPoint len = event->pos() - m_lastMousePos;
        m_camHorizAngle+=len.x()*0.5f;
        m_camVertAngle+=len.y()*0.5f;
        m_camVertAngle = qBound(-89.0f, m_camVertAngle, 89.0f);
        setCam();
        update();
    }
    m_lastMousePos = event->pos();
}

void GlPainter::wheelEvent(QWheelEvent *event)
{
    m_camDistance -= event->angleDelta().y() * 0.005f;
    m_camDistance = qBound(2.0f, m_camDistance, 20.0f);
    setCam();
    update();
}