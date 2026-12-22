#pragma once
#include "graphics.hpp"

// Все режимы имеют один контракт: получить цвет пикселя из исходного кадра.
struct IPixelEffect {
    virtual Color pixel(const Frame& b,int x,int y,float factor) const=0; // Вычисляет итоговый цвет, не меняя входной кадр.
    virtual ~IPixelEffect()=default; // Виртуальный деструктор для наследников.
};

struct RawEffect final : IPixelEffect {
    Color pixel(const Frame& b,int x,int y,float) const override { return b.color[y*W+x]; } // Возвращает исходный цвет без обработки.
};

struct VelocityEffect final : IPixelEffect {
    // Кодирует направление движения красным и зелёным каналами.
    Color pixel(const Frame& b,int x,int y,float) const override {
        Vec2 v=b.velocity[y*W+x];
        return {.5f+v.x/W*15,.5f-v.y/H*15,.5f};
    }
};

class MotionBlur final : public IPixelEffect {
    // Билинейно смешивает четыре соседних пикселя.
    static Color sample(const Frame& b,float x,float y) {
        x=std::clamp(x,0.f,float(W-1)); y=std::clamp(y,0.f,float(H-1));
        int x0=int(x),y0=int(y),x1=std::min(W-1,x0+1),y1=std::min(H-1,y0+1);
        float tx=x-x0,ty=y-y0;
        Color top=b.color[y0*W+x0]*(1-tx)+b.color[y0*W+x1]*tx;
        Color bottom=b.color[y1*W+x0]*(1-tx)+b.color[y1*W+x1]*tx;
        return top*(1-ty)+bottom*ty;
    }
public:
    // Усредняет 17 цветов вдоль направления движения.
    Color pixel(const Frame& b,int x,int y,float factor) const override {
        int i=y*W+x;
        float dx=b.velocity[i].x*factor,dy=b.velocity[i].y*factor;
        float length=std::sqrt(dx*dx+dy*dy);
        if(length<.5f) return b.color[i];
        if(length>70) { dx*=70/length;dy*=70/length; }
        Color sum{};
        for(int s=0;s<17;s++) {
            float k=float(s)/16-.5f;
            sum=sum+sample(b,x+dx*k,y+dy*k);
        }
        return sum*(1.f/17);
    }
};

class CompareEffect final : public IPixelEffect {
    const IPixelEffect& left;
    const IPixelEffect& right;
public:
    CompareEffect(const IPixelEffect& a,const IPixelEffect& b):left(a),right(b){} // Получает два готовых эффекта для сравнения.
    // Слева показывает первый режим, справа второй, между ними белая линия.
    Color pixel(const Frame& b,int x,int y,float factor) const override {
        if(x==W/2 || x==W/2-1) return {1,1,1};
        return (x<W/2?left:right).pixel(b,x,y,factor);
    }
};

class Pipeline {
    const IScene& scene;
    const IRenderer& renderer;
    Frame frame;
    std::vector<std::uint32_t> image=std::vector<std::uint32_t>(W*H);

    // Переводит вещественные RGB-компоненты в 32-битный формат GDI.
    static std::uint32_t pack(Color c) {
        auto byte=[](float v){return std::uint32_t(std::lround(255*std::clamp(v,0.f,1.f)));}; // Компонента 0–255.
        return (byte(c.x)<<16)|(byte(c.y)<<8)|byte(c.z);
    }
public:
    Pipeline(const IScene& s,const IRenderer& r):scene(s),renderer(r){} // Принимает сцену и рендерер через интерфейсы.
    void draw(float t,float prev) { renderer.render(frame,scene.objects(t,prev)); } // Первый проход: формирует буферы цвета, глубины и скорости.
    // Второй проход: применяет переданный эффект ко всему кадру.
    void process(const IPixelEffect& effect,float dt,float exposure) {
        float factor=exposure/std::max(dt,.001f);
        for(int y=0;y<H;y++) for(int x=0;x<W;x++)
            image[y*W+x]=pack(effect.pixel(frame,x,y,factor));
    }
    const std::vector<std::uint32_t>& pixels() const { return image; } // Возвращает готовое изображение для вывода.
    const Frame& buffers() const { return frame; } // Даёт доступ к исходным буферам только для чтения.
};
