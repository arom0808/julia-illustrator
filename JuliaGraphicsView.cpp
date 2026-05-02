#include "JuliaGraphicsView.h"

JuliaGraphicsView::JuliaGraphicsView(QWidget* parent, QRectF start_real_rect, PainterParams start_painter_params)
    : QGraphicsView(parent), show_image(max_size, QImage::Format_RGB32) {
    this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // Отключим скроллбар по горизонтали
    this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);   // Отключим скроллбар по вертикали
    this->setAlignment(Qt::AlignCenter);                        // Делаем привязку содержимого к центру
    this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    this->setMinimumSize(min_size);
    this->setMaximumSize(max_size);
    scene = new QGraphicsScene(this);
    this->setScene(scene);
    sz = this->size();
    real_rect = start_real_rect;
    painter_params = start_painter_params;
    updateDerivedPainterParams();
    zoom_out_button = new QPushButton(QIcon("zoom_out_icon.png"), "", this);
    zoom_in_button = new QPushButton(QIcon("zoom_in_icon.png"), "", this);
    zoom_out_button->resize(50, 50), zoom_out_button->setIconSize(QSize(40, 40));
    zoom_in_button->resize(50, 50), zoom_in_button->setIconSize(QSize(40, 40));
    zoom_out_button->setFlat(true), zoom_in_button->setFlat(true);
    zoom_out_button->move(0, 50);
    connect(zoom_out_button, &QPushButton::clicked, this, &JuliaGraphicsView::ZoomOut);
    connect(zoom_in_button, &QPushButton::clicked, this, &JuliaGraphicsView::ZoomIn);
    timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, &JuliaGraphicsView::slotAlarmTimer);
    startRenderTimer();
}

JuliaGraphicsView::~JuliaGraphicsView()
{
    delete scene;
    delete timer;
    delete zoom_out_button;
    if (rubberBand) delete rubberBand;
}

void JuliaGraphicsView::changeRealRect(QRectF new_real_rect)
{
    startRenderTimer();
    updateByInputResize(new_real_rect);
}

void JuliaGraphicsView::changePainterParams(PainterParams new_painter_params)
{
    startRenderTimer();
    painter_params = new_painter_params;
    updateDerivedPainterParams();
    iters_arr_params_changed=true;
}

void JuliaGraphicsView::changeColor(ColorChangeParams ccp)
{
    startRenderTimer();
    updateColorByChange(ccp);
}

void JuliaGraphicsView::ZoomOut()
{
    startRenderTimer();
    QPointF real_center = real_rect.center();
    QSizeF real_size = QSizeF(real_rect.size()) * zoom_k;
    real_rect = QRectF(real_center - QPointF(real_size.width(), real_size.height()) / 2, real_size);
    iters_arr_params_changed = true;
}

void JuliaGraphicsView::ZoomIn()
{
    startRenderTimer();
    QPointF real_center = real_rect.center();
    QSizeF real_size = QSizeF(real_rect.size()) / zoom_k;
    real_rect = QRectF(real_center - QPointF(real_size.width(), real_size.height()) / 2, real_size);
    iters_arr_params_changed = true;
}


void JuliaGraphicsView::slotAlarmTimer()
{
    // std::cout<<this->size().width() <<" "<< this->size().height()<<"\n";
    // std::cout.flush();
    // std::cout<<real_rect.left()<<" "<<real_rect.right()<<" "<<real_rect.bottom()<<" "<<real_rect.top()<<"\n";
    // std::cout.flush();
    Render();
    emit realRectChanged(real_rect);
}

void JuliaGraphicsView::resizeEvent(QResizeEvent *event)
{
    startRenderTimer();
    updateByResize(event->size());
    QGraphicsView::resizeEvent(event);
}

void JuliaGraphicsView::mousePressEvent(QMouseEvent *event)
{
    origin = event->pos();
    if (!rubberBand) rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    rubberBand->setGeometry(QRect(origin, QSize()));
    rubberBand->show();
}

void JuliaGraphicsView::mouseMoveEvent(QMouseEvent *event)
{
    rubberBand->setGeometry(transformSelectRect(QRect(origin, event->pos())).normalized());
}

void JuliaGraphicsView::mouseReleaseEvent(QMouseEvent *event)
{
    QRect select_rect = transformSelectRect(QRect(origin, event->pos())).normalized();
    if(select_rect.height() >= 20 && select_rect.width() >= 20){
        startRenderTimer();
        updateBySelect(select_rect);
    }
    rubberBand->hide();
}

void JuliaGraphicsView::startRenderTimer()
{
    timer->start(render_delay);
}

QRect JuliaGraphicsView::transformSelectRect(QRect c)
{
    auto a = sz.scaled(c.size(), Qt::KeepAspectRatio);
    if (c.width() > 0 && c.height() < 0) a.setWidth(-a.width());
    else if (c.width() < 0 && c.height() > 0) a.setHeight(-a.height());
    return QRect(origin, a);
}

void JuliaGraphicsView::updateColorByChange(ColorChangeParams ccp)
{
    for (int i = 0; i < 3; ++i){
        color_params[i].coef = ccp.change_speeds[i];
        color_params[i].diap = ccp.diaps[i];
        color_params[i].delta = qAsin((1.0 * ccp.start_color[i] - 255 + ccp.diaps[i])/ccp.diaps[i]);
    }
}

void JuliaGraphicsView::updateByResize(QSize new_size)
{
    QPointF real_center = real_rect.center();
    QSizeF real_size = real_rect.size();
    real_size.rwidth() *= qreal(new_size.width()) / qreal(sz.width());
    real_size.rheight() *= qreal(new_size.height()) / qreal(sz.height());
    real_rect = QRectF(real_center - QPointF(real_size.width(), real_size.height()) / 2, real_size);
    sz = new_size;
    iters_arr_params_changed = true;
}

void JuliaGraphicsView::updateBySelect(QRect select_rect)
{
    QSizeF scaled_select_size = sz.toSizeF().scaled(select_rect.size(), Qt::KeepAspectRatio);
    QRectF scaled_select_rect(select_rect.center().toPointF() - QPointF(scaled_select_size.width(), scaled_select_size.height()) / 2,
                              scaled_select_size);
    qreal real_screen_coef = real_rect.size().width() / qreal(sz.width());
    qreal new_old_coef = qreal(scaled_select_rect.width()) / qreal(sz.width());
    real_rect = QRectF(QPointF(real_rect.left() + real_screen_coef * scaled_select_rect.left(),
                               real_rect.top() + real_screen_coef * scaled_select_rect.top()),
                       real_rect.size() * new_old_coef);
    iters_arr_params_changed = true;
}

void JuliaGraphicsView::updateByInputResize(QRectF new_real_rect)
{
    QSizeF new_real_size = sz.toSizeF().scaled(new_real_rect.normalized().size(), Qt::KeepAspectRatio);
    real_rect = QRectF(new_real_rect.center() - QPointF(new_real_size.width(), new_real_size.height()) / 2, new_real_size);
    iters_arr_params_changed = true;
}

void JuliaGraphicsView::updateDerivedPainterParams()
{
    double sd = qSqrt(std::abs(painter_params.c) * 4 + 1);
    derived_painter_params.R = qCeil(1 + sd);
    derived_painter_params.k = (M_E - 1) / derived_painter_params.R;
    iters_arr_params_changed = true;
}

void JuliaGraphicsView::Render()
{
    if(iters_arr_params_changed){
        GenItersArr();
        iters_arr_params_changed = false;
    }
    PaintPixels();
}

void JuliaGraphicsView::GenItersArr()
{
    qreal xk = real_rect.width() / qreal(sz.width()), xb = real_rect.left();
    qreal yk = real_rect.height() / qreal(sz.height()), yb = real_rect.top();
    for (int dx = 0; dx < sz.width(); ++dx) {
        qreal x = xk * qreal(dx) + xb;
        for (int dy = 0; dy < sz.height(); ++dy) {
            qreal y = yk * qreal(dy) + yb;
            pixel_iters[dx][dy] = get_iteration(std::complex<double>(x,y));
        }
    }
}

void JuliaGraphicsView::PaintPixels()
{
    for (int dx = 0; dx < sz.width(); ++dx)
        for (int dy = 0; dy < sz.height(); ++dy)
            show_image.setPixelColor(dx, dy, get_color(QPoint(dx, dy)));
    scene->clear();
    scene->addPixmap(QPixmap::fromImage(show_image).copy(QRect(QPoint(0,0), sz)));
}

QColor JuliaGraphicsView::get_color(QPoint point)
{
    auto iter = pixel_iters[point.x()][point.y()];
    // return QColor(int(iter)%256, int(ite)%256, int(iter)%256);
    return QColor(get_color(iter, color_params[0]),
                  get_color(iter, color_params[1]),
                  get_color(iter, color_params[2]));
}

unsigned char JuliaGraphicsView::get_color(int iter, ChannelParam c_p)
{
    return (unsigned char)(qAbs(qSin(c_p.coef * iter + c_p.delta) * c_p.diap)) + (255 - c_p.diap);
}

double JuliaGraphicsView::get_iteration(std::complex<double> z0)
{
    double iter = 0;
    for (auto z = z0; std::abs(z) <= derived_painter_params.R && iter < painter_params.max_iters; ++iter) {
        z = z * z + painter_params.c;
    }
    if (iter > 0) iter += -qLn(std::abs(z0) * derived_painter_params.k + 1) + 1;
    return iter;
}
