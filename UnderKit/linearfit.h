#ifndef CLINEARFIT_H
#define CLINEARFIT_H

#pragma once

class CLinearFit
{
public:
     CLinearFit(int N, const double *x, const double *y);
     ~CLinearFit(void) = default;

     double GetErr(void) const { return m_Err; }
     double GetSlope(void) const { return m_K; }
     double GetConstant() const { return m_B; }
     double GetLine(int N, const double *x, double *y);
     double GetY(double x) {return m_K*x + m_B;}

private:
    double m_K, m_B;	
    double m_Err;
};

#endif 
