k = 1;
xi = 0.1;
fn = 5;
wn = 2 * pi * fn;
dt = 0.005;

H = tf(k * wn^2, [1, 2*xi*wn, wn^2]);
sys_c = ss(H);
sys_d = c2d(sys_c, dt, 'zoh');

Ad = sys_d.A;
Bd = sys_d.B;
Cd = sys_d.C;
Dd = sys_d.D;