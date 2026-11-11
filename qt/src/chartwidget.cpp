#include "chartwidget.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPaintEvent>
#include <QtMath>

namespace {
const QColor kPalette[] = {
    QColor("#4F86F7"), QColor("#F2994A"), QColor("#27AE60"), QColor("#EB5757"),
    QColor("#9B51E0"), QColor("#2D9CDB"), QColor("#F2C94C"), QColor("#6FCF97"),
};
const int kPaletteCount = 8;
}  // namespace

ChartWidget::ChartWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background:#FFFFFF;border:1px solid #E3E8EF;border-radius:10px;");
}

QColor ChartWidget::colorAt(int index) const {
    return kPalette[index % kPaletteCount];
}

void ChartWidget::setBar(const QString& title, const QStringList& labels,
                         const QVector<double>& values) {
    type_ = Bar;
    title_ = title;
    labels_ = labels;
    values_ = values;
    update();
}

void ChartWidget::setPie(const QString& title, const QStringList& labels,
                         const QVector<double>& values) {
    type_ = Pie;
    title_ = title;
    labels_ = labels;
    values_ = values;
    update();
}

void ChartWidget::clear() {
    labels_.clear();
    values_.clear();
    update();
}

void ChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // 标题
    p.setPen(QColor("#1B2A41"));
    QFont f = font();
    f.setPixelSize(15);
    f.setBold(true);
    p.setFont(f);
    p.drawText(QRectF(16, 10, width() - 32, 26), Qt::AlignLeft | Qt::AlignVCenter, title_);

    if (values_.isEmpty()) {
        p.setPen(QColor("#8A98AB"));
        p.drawText(rect(), Qt::AlignCenter, "暂无数据");
        return;
    }

    QRectF area(16, 44, width() - 32, height() - 60);
    if (type_ == Bar) paintBar(p, area);
    else paintPie(p, area);
}

void ChartWidget::paintBar(QPainter& p, const QRectF& area) {
    const int n = values_.size();
    if (n == 0) return;

    double maxV = 0;
    for (double v : values_) maxV = qMax(maxV, v);
    if (maxV <= 0) maxV = 1;

    const int labelW = 96;
    const int valueW = 64;
    const int rowH = qMin(38, int(area.height() / n));
    const double barMax = area.width() - labelW - valueW - 12;

    QFont f = font();
    f.setPixelSize(13);
    p.setFont(f);

    for (int i = 0; i < n; ++i) {
        double y = area.top() + i * rowH;
        QRectF row(area.left(), y, area.width(), rowH - 6);

        p.setPen(QColor("#44546A"));
        p.drawText(QRectF(row.left(), row.top(), labelW, row.height()),
                   Qt::AlignRight | Qt::AlignVCenter, labels_.value(i));

        double w = barMax * (values_[i] / maxV);
        QRectF bar(row.left() + labelW + 8, row.top() + row.height() * 0.22,
                   qMax(2.0, w), row.height() * 0.56);
        p.setPen(Qt::NoPen);
        p.setBrush(colorAt(i));
        p.drawRoundedRect(bar, 4, 4);

        p.setPen(QColor("#1B2A41"));
        p.drawText(QRectF(bar.right() + 8, row.top(), valueW, row.height()),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::number(values_[i], 'f', 1));
    }
}

void ChartWidget::paintPie(QPainter& p, const QRectF& area) {
    double total = 0;
    for (double v : values_) total += v;
    if (total <= 0) return;

    // 左侧饼，右侧图例
    int legendW = 190;
    QRectF pieArea(area.left(), area.top(), area.width() - legendW, area.height());
    double side = qMin(pieArea.width(), pieArea.height()) - 16;
    QRectF pieRect(pieArea.center().x() - side / 2, pieArea.center().y() - side / 2, side, side);

    int startAngle = 90 * 16;
    for (int i = 0; i < values_.size(); ++i) {
        int span = int(qRound(values_[i] / total * 360 * 16));
        p.setPen(QPen(Qt::white, 1));
        p.setBrush(colorAt(i));
        p.drawPie(pieRect, startAngle, -span);
        startAngle -= span;
    }

    // 图例
    QFont f = font();
    f.setPixelSize(13);
    p.setFont(f);
    double y = area.top() + 6;
    for (int i = 0; i < labels_.size(); ++i) {
        QRectF sw(area.right() - legendW + 6, y + 3, 12, 12);
        p.setPen(Qt::NoPen);
        p.setBrush(colorAt(i));
        p.drawRoundedRect(sw, 3, 3);

        p.setPen(QColor("#33415C"));
        double pct = values_[i] / total * 100.0;
        QString text = QString("%1  %2%")
                           .arg(labels_.value(i))
                           .arg(pct, 0, 'f', 1);
        p.drawText(QRectF(sw.right() + 8, y, legendW - 30, 18),
                   Qt::AlignLeft | Qt::AlignVCenter, text);
        y += 22;
    }
}
