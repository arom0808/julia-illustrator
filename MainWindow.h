#pragma once

#include <QMainWindow>
#include "JuliaGraphicsView.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void realRectChanged(QRectF new_real_rect);
    void painterParamsChanged(JuliaGraphicsView::PainterParams new_painter_params);

public slots:
    void changeRealRect(QRectF new_real_rect);

private slots:
    void on_realRectApplyButton_clicked();

    void on_painterParamsApplyButton_clicked();

private:
    Ui::MainWindow *ui;
    JuliaGraphicsView *juliaPicture;
    QRectF getRealRectFromSpinBox();
    JuliaGraphicsView::PainterParams getPaintParamsFromSpinBox();
    void setRealRectToSpinBox(QRectF real_rect);
};
