Tp = 0.005;
k = 2;
ksi = 0.1;
f_n = 5;
omega_n = 2*pi*f_n;
H = tf(k*omega_n^2,[1 2*ksi*omega_n omega_n^2]);
Hd = c2d(H,Tp,'tustin');
clc;
disp(Hd);