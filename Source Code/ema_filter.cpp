#include "ema_filter.h"

EMA_Filter::EMA_Filter(QObject *parent) : QObject{parent}
{
    alpha = 0.0;
    output_after_filter = 0.00;
}

float EMA_Filter::filter(float filter_value)
{
    output_after_filter = alpha * filter_value + (1 - alpha) * output_after_filter;
    return output_after_filter;
}

void EMA_Filter::setAlpha(const float &alpha_filter)
{
    alpha = alpha_filter;
}

float EMA_Filter::getAlpha() const
{
    return alpha;
}

float EMA_Filter::getOutput_after_filter() const
{
    return output_after_filter;
}
