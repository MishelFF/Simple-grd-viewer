#pragma once
#include <QObject>
#include <QPointf>

class GrdSurface{
public:
    GrdSurface(const QString & fileName);
    int nx()const{ return m_nx;};
    int ny()const{ return m_ny;};
    QPointF origin()const{return m_origin;}
    QPointF space()const{return m_space;}
    float values(int index)const{return m_values[index];}; 
    void minMaxValues(float& minValue,float& maxValue)const{minValue=m_minValue;maxValue=m_maxValue;}   
    void buildPlane(float level);
private:
    int m_nx,m_ny;
    QPointF m_origin;
    QPointF m_space;
    float m_minValue;
    float m_maxValue;
    std::vector <float> m_values;
};

class FieldModel:QObject {
        Q_OBJECT
public:
    FieldModel();
    ~FieldModel();
    int loadSurfaces();
    QPointF getCenter();
    QPointF getSize();
    GrdSurface& top(){return *m_topSurface;};
    GrdSurface& bottom(){return *m_bottomSurface;};
    GrdSurface& parameter(){return *m_parameterSurface;};
private:
    GrdSurface *m_topSurface=nullptr;
    GrdSurface *m_bottomSurface=nullptr;
    GrdSurface *m_parameterSurface=nullptr;
};    