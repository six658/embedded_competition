

double mysin(double x)
{
    double result=0.0;
    double term=x;
    double numerator=x;
    double denominator=1.0;
    int i;
    for(i=1;i<=10;i++){
        result+=term;
        numerator*=-x*x;
        denominator*=(2*i)*(2*i+1);
        term=numerator/denominator;
    }
	return result;
}

double mycos(double x)
{
    double result=1.0;
    double term=1.0;
    double numerator=1.0;
    double denominator=1.0;
    int i;
    for(i=1;i<=10;i++){
        numerator*=-x*x;
        denominator*=(2*i-1)*(2*i);
        term=numerator/denominator;
        result+=term;
    }
	return result;
}