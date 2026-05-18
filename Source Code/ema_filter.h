#ifndef EMA_FILTER_H
#define EMA_FILTER_H

#include <QObject>

class EMA_Filter : public QObject
{
public:
    explicit EMA_Filter(QObject *parent = nullptr);

    float filter(float filter_value);

    void setAlpha(const float& alpha_filter);

    float getAlpha() const;
    float getOutput_after_filter() const;

private:
    float alpha;
    float output_after_filter;
};

#endif // EMA_FILTER_H
