#pragma once

#include <QGraphicsView>
#include <QObject>
#include <QWidget>
#include <QTimer>
#include <QRubberBand>
#include <QPoint>
#include <QMouseEvent>
#include <QSize>
#include <QColor>
#include <QtMath>
#include <complex>
#include <array>
#include <QPushButton>

class JuliaGraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    struct PainterParams{
        int max_iters;
        std::complex<double> c;
    };
    struct DerivedPainterParams{
        double R, k;
    };
    struct ColorChangeParams{
        std::array<int, 3> start_color;
        std::array<double, 3> change_speeds;
        std::array<int, 3> diaps;
    };

    explicit JuliaGraphicsView(QWidget *parent = nullptr, QRectF start_real_rect = default_start_real_rect,
                                PainterParams start_painter_params = default_painter_params);
    ~JuliaGraphicsView();
    QPushButton* get_zoom_out_button() {
        return zoom_out_button;
    }
    QPushButton* get_zoom_in_button() {
        return zoom_in_button;
    }

private:
    constexpr static PainterParams default_painter_params = PainterParams{10, std::complex<double>(0, 0)};
    constexpr static QSize min_size = QSize(100, 100), max_size = QSize(1920, 1080);
    constexpr static QRectF default_start_real_rect = QRectF(-1, -1, 2, 2);
    constexpr static int render_delay = 100;
    constexpr static qreal zoom_k = 1.5;
    struct ChannelParam{
        double coef, delta;
        int diap;
    };
    using ColorParam = std::array<ChannelParam, 3>;


    QGraphicsScene *scene;
    QTimer *timer;
    QRubberBand* rubberBand = nullptr;
    QPushButton* zoom_out_button = nullptr, *zoom_in_button =nullptr;
    QPoint origin;
    QRectF real_rect;
    QSize sz;
    PainterParams painter_params;
    DerivedPainterParams derived_painter_params;
    QImage show_image;
    std::array<std::array<double, max_size.height()>, max_size.width()> pixel_iters;
    ColorParam color_params = {ChannelParam{0.08, 2, 200},ChannelParam{0.03, 2, 200},ChannelParam{0.13, 2, 200}};
    bool iters_arr_params_changed = true;




signals:
    void realRectChanged(QRectF new_real_rect);

public slots:
    void changeRealRect(QRectF new_real_rect);
    void changePainterParams(PainterParams new_painter_params);
    void changeColor(ColorChangeParams ccp);
    void ZoomOut();
    void ZoomIn();

private slots:
    void slotAlarmTimer();

private:
    void resizeEvent(QResizeEvent *event);
    void mousePressEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void startRenderTimer();
    QRect transformSelectRect(QRect c);

    void updateColorByChange(ColorChangeParams ccp);

    void updateByResize(QSize new_size);
    void updateBySelect(QRect select_rect);
    void updateByInputResize(QRectF new_real_rect);

    void updateDerivedPainterParams();

    void Render();
    void GenItersArr();
    void PaintPixels();

    QColor get_color(QPoint point);
    unsigned char get_color(int iter, ChannelParam c_p);
    double get_iteration(std::complex<double> z);
};
