#include "MainWindow.h"
#include "./ui_MainWindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    juliaPicture = new JuliaGraphicsView(this, getRealRectFromSpinBox(), getPaintParamsFromSpinBox());
    ui->horizontalLayout->addWidget(juliaPicture, 1);
    connect(this, &MainWindow::realRectChanged, juliaPicture, &JuliaGraphicsView::changeRealRect);
    connect(juliaPicture, &JuliaGraphicsView::realRectChanged, this, &MainWindow::changeRealRect);
    connect(this, &MainWindow::painterParamsChanged, juliaPicture, &JuliaGraphicsView::changePainterParams);
    QWidget::setTabOrder({ui->maxItersSpinBox,ui->cRealSpinBox,ui->cImaginarySpinBox, ui->painterParamsApplyButton,
                            ui->leftSpinBox, ui->rightSpinBox, ui->bottomSpinBox, ui->topSpinBox,
                          ui->realRectApplyButton, juliaPicture->get_zoom_out_button()});
}

MainWindow::~MainWindow()
{
    delete ui;
}



QRectF MainWindow::getRealRectFromSpinBox()
{
    return QRectF(QPointF(ui->leftSpinBox->value(), ui->bottomSpinBox->value()),
                  QPointF(ui->rightSpinBox->value(), ui->topSpinBox->value()));
}

JuliaGraphicsView::PainterParams MainWindow::getPaintParamsFromSpinBox()
{
    return {ui->maxItersSpinBox->value(), std::complex<double>(ui->cRealSpinBox->value(), ui->cImaginarySpinBox->value())};
}

void MainWindow::setRealRectToSpinBox(QRectF real_rect)
{
    ui->leftSpinBox->setValue(real_rect.left());
    ui->rightSpinBox->setValue(real_rect.right());
    ui->bottomSpinBox->setValue(real_rect.top());
    ui->topSpinBox->setValue(real_rect.bottom());
}


void MainWindow::on_realRectApplyButton_clicked()
{
    emit realRectChanged(getRealRectFromSpinBox());
}


void MainWindow::on_painterParamsApplyButton_clicked()
{
    emit painterParamsChanged(getPaintParamsFromSpinBox());
}

