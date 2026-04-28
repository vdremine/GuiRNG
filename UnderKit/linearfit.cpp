#include <cmath>
#include <UnderKit/linearfit.h>

CLinearFit::CLinearFit(int N, const double *x, const double *y)
{
    double x1;
    double x2;
    double y1;
    double xy;
    x1=x2=y1=xy=0.0;
    int i;
    for( i = 0; i < N; i++ ) {
        x1 += x[i];
        x2 += x[i]*x[i];
        xy += x[i]*y[i];
        y1 += y[i];
    }
    double det = x2*N - x1*x1;
    m_K = (xy*N - x1*y1) / det;
    m_B = (x2*y1 - x1*xy) / det;

    m_Err = 0.0;
    for( i = 0; i < N; i++ )
        m_Err += pow( y[i] - (m_K*x[i] + m_B), 2 );
    m_Err = sqrt(m_Err)/N;
}

double CLinearFit::GetLine(int N, const double *x, double *y)
{
    int i;
    for( i = 0; i < N; i++ )
        y[i] = m_K*x[i] + m_B;
    return m_Err;
}
