#pragma once
#include <QColor>
#include <QStringList>
#include <QVector>
#include <QWidget>

// 简单的柱状图 / 饼图控件（QPainter 手绘，不依赖 QtCharts）
class ChartWidget : public QWidget {
    Q_OBJECT
public:
    enum Type { Bar, Pie };
    explicit ChartWidget(QWidget* parent = nullptr);

    void setBar(const QString& title, const QStringList& labels, const QVector<double>& values);
    void setPie(const QString& title, const QStringList& labels, const QVector<double>& values);
    void clear();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QColor colorAt(int index) const;
    void paintBar(QPainter& p, const QRectF& area);
    void paintPie(QPainter& p, const QRectF& area);

    Type type_ = Bar;
    QString title_;
    QStringList labels_;
    QVector<double> values_;
};
