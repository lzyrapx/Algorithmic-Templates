#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <random>
#include <utility>
#include <vector>

/****************************** 0. 基础定义与精度控制 ******************************/

using flt = double;  // 精度不够试试改成 long double
const flt eps = 1e-12, inf = 1e30, PI = acos(-1.0);

template <typename T>
inline T sqr(T x) {
  return x * x;
}

// 相对+绝对误差比较，相等返回 0，否则返回 a - b，O(1)
inline flt cmp(flt a, flt b, flt e = eps) {
  return fabs(a - b) >= e + fabs(a) * e ? a - b : 0;
}

// 符号函数：小于 -e 返回 -1，大于 e 返回 1，否则返回 0，O(1)
inline int sgn(flt x, flt e = eps) { return x < -e ? -1 : (x > e); }

// 修正接近 0 的浮点误差（常用于 sqrt 前防止出现 -1e-15），O(1)
inline flt fix(flt x, flt e = eps) { return cmp(x, 0, e); }

struct point {
  flt x, y;
  point(flt x = 0, flt y = 0) : x(x), y(y) {}
  bool operator<(const point& rhs) const {
    return cmp(x, rhs.x) < 0 || (cmp(x, rhs.x) == 0 && cmp(y, rhs.y) < 0);
  }
  bool operator==(const point& rhs) const {
    return cmp(x, rhs.x) == 0 && cmp(y, rhs.y) == 0;
  }
  point operator+(const point& rhs) const {
    return point(x + rhs.x, y + rhs.y);
  }
  point operator-(const point& rhs) const {
    return point(x - rhs.x, y - rhs.y);
  }
  point operator*(const flt k) const { return point(x * k, y * k); }
  point operator/(const flt k) const { return point(x / k, y / k); }
  // 逆时针旋转 90 度，O(1)
  point operator~() const { return point(-y, x); }
  // 点积与叉积，O(1)
  flt dot(const point& rhs) const { return x * rhs.x + y * rhs.y; }
  flt det(const point& rhs) const { return x * rhs.y - y * rhs.x; }
  // 模长的平方与模长，O(1)
  flt norm2() const { return x * x + y * y; }
  flt norm() const { return hypot(x, y); }
  // 逆时针旋转 a 弧度，O(1)
  point rot(flt a) const {
    return point(x * cos(a) - y * sin(a), x * sin(a) + y * cos(a));
  }
  // 使用预先算好的 cos/sin 逆时针旋转，O(1)
  point rot(flt cosa, flt sina) const {
    return point(x * cosa - y * sina, x * sina + y * cosa);
  }
  // 将向量长度缩放为 a（零向量安全处理），O(1)
  point trunc(flt a = 1.0) const {
    flt d = norm();
    return sgn(d) == 0 ? *this : (*this) * (a / d);
  }
};

using poly_t = std::vector<point>;

/****************************** 1. 点、线、线段与极角 ******************************/

// 判断点 O 是否在线段 AB 上（含端点），O(1)
bool OnSeg(const point& A, const point& B, const point& O) {
  return sgn((A - O).det(B - O)) == 0 && sgn((A - O).dot(B - O)) <= 0;
}

// 判断直线 AB 与直线 CD 是否平行（或重合），O(1)
bool IsParallel(const point& A, const point& B, const point& C,
                const point& D) {
  return sgn((B - A).det(D - C)) == 0;
}

// 判断线段 AB 与线段 CD 是否相交，若相交将交点存入 P（共线重叠返回其中一公共端点），O(1)
bool SegInter(const point& A, const point& B, const point& C, const point& D,
              point& P) {
  if (OnSeg(A, B, C)) {
    P = C;
    return true;
  }
  if (OnSeg(A, B, D)) {
    P = D;
    return true;
  }
  if (OnSeg(C, D, A)) {
    P = A;
    return true;
  }
  if (OnSeg(C, D, B)) {
    P = B;
    return true;
  }
  point AB(B - A), CD(D - C);
  if (sgn(AB.det(CD)) == 0) return false;
  int d1 = sgn(AB.det(C - A)) * sgn(AB.det(D - A));
  int d2 = sgn(CD.det(A - C)) * sgn(CD.det(B - C));
  P = A + AB * (CD.det(C - A) / CD.det(AB));
  return d1 < 0 && d2 < 0;
}

// 求直线 AB 与直线 CD 的交点并存入 P，平行返回 false，O(1)
bool LineInter(const point& A, const point& B, const point& C, const point& D,
               point& P) {
  point AB(B - A), CD(D - C);
  if (sgn(AB.det(CD)) == 0) return false;
  P = A + AB * (CD.det(C - A) / CD.det(AB));
  return true;
}

// 求点 O 到直线 AB 的距离，O(1)
flt Dis2Line(const point& A, const point& B, const point& O) {
  return fabs((B - A).det(O - A)) / (B - A).norm();
}

// 求点 O 到线段 AB 的最短距离，O(1)
flt Dis2Seg(const point& A, const point& B, const point& O) {
  if (sgn((O - A).dot(B - A)) < 0) return (O - A).norm();
  if (sgn((O - B).dot(A - B)) < 0) return (O - B).norm();
  return fabs((O - A).det(B - A) / (A - B).norm());
}

// 求线段 AB 与线段 CD 的最短距离，O(1)
flt DisSeg2Seg(const point& A, const point& B, const point& C, const point& D) {
  point O;
  if (SegInter(A, B, C, D, O)) return 0;
  return std::min(std::min(Dis2Seg(A, B, C), Dis2Seg(A, B, D)),
                  std::min(Dis2Seg(C, D, A), Dis2Seg(C, D, B)));
}

// 将直线 AB 沿逆时针法向量方向平移 len 距离，O(1)
void move_d(point& A, point& B, const flt len) {
  point D = ~(B - A).trunc();
  A = A + (D * len), B = B + (D * len);
}

// 求点 O 在直线 AB 上的投影点，O(1)
point project(const point& A, const point& B, const point& O) {
  point AB = B - A;
  return A + AB * (AB.dot(O - A) / AB.norm2());
}

// 求点 O 关于直线 AB 的对称点，O(1)
point reflect(const point& A, const point& B, const point& O) {
  point AB = B - A;
  return (A + AB * (AB.dot(O - A) / AB.norm2())) * 2 - O;
}

// 求向量 A 到向量 B 的有向夹角（逆时针为正，范围 (-PI, PI]），O(1)
flt Angle(const point& A, const point& B) {
  return atan2(A.det(B), A.dot(B));
}

// 判断点所在半平面（上半平面及 x 正半轴为 0，其余为 1），用于极角序，O(1)
int quad(const point& p) {
  return sgn(p.y) < 0 || (sgn(p.y) == 0 && sgn(p.x) < 0);
}

// 极角比较器：按 [0, 2*PI) 逆时针排序，同极角按模长升序（避免 atan2 精度问题），O(1)
bool PolarCmp(const point& a, const point& b) {
  int qa = quad(a), qb = quad(b);
  if (qa != qb) return qa < qb;
  int d = sgn(a.det(b));
  return d != 0 ? d > 0 : sgn(a.norm2() - b.norm2()) < 0;
}

/****************************** 2. 三角形与圆的工具 ******************************/

// 判断两圆 (A, ra) 与 (B, rb) 是否相交（含相切），交点存入 P 和 Q，O(1)
bool intersect(const point& A, flt ra, const point& B, flt rb, point& P,
               point& Q) {
  point AB(B - A);
  flt dis = AB.norm();
  if (sgn(dis) == 0) return false;  // 同心圆特判，防止除零
  if (sgn(dis - (ra + rb)) > 0 || sgn(dis - fabs(ra - rb)) < 0) return false;
  flt cosa = (dis * dis + ra * ra - rb * rb) / (2 * dis * ra);
  flt sina = sqrt(fix(1.0 - cosa * cosa));
  AB = AB * (ra / dis);
  P = AB.rot(cosa, +sina) + A;
  Q = AB.rot(cosa, -sina) + A;
  return true;
}

// 判断直线 AB 与圆 (O, r) 是否相交（含相切），交点存入 P 和 Q，O(1)
bool intersect(const point& A, const point& B, const point& O, flt r, point& P,
               point& Q) {
  point AB(B - A), AO(O - A);
  flt dis = fabs(AB.det(AO)) / AB.norm();
  if (sgn(dis - r) > 0) return false;
  point M = A + AB * (AB.dot(AO) / AB.norm2());
  dis = sqrt(fix(r * r - dis * dis));
  AB = AB.trunc(dis);
  P = M + AB, Q = M - AB;
  return true;
}

// 求三角形外心（需保证 A, B, C 不共线），O(1)
point Circumcenter(const point& A, const point& B, const point& C) {
  point a = B - A, b = C - A;
  flt d = 2.0 * a.det(b);
  if (sgn(d) == 0) return A;
  return A + (~a * b.norm2() - ~b * a.norm2()) / d;
}

// 求三角形内心，O(1)
point Incenter(const point& A, const point& B, const point& C) {
  flt a = (B - C).norm(), b = (A - C).norm(), c = (A - B).norm();
  return (A * a + B * b + C * c) / (a + b + c);
}

// 求三角形垂心，O(1)
point Orthocenter(const point& A, const point& B, const point& C) {
  return A + B + C - Circumcenter(A, B, C) * 2.0;
}

// 过点 P 求圆 (O, r) 的切点，返回切点个数 (0/1/2)，切点存入 T1, T2，O(1)
int TangentPointCircle(const point& O, flt r, const point& P, point& T1,
                       point& T2) {
  point v = P - O;
  flt d = v.norm();
  int c = sgn(d - r);
  if (c < 0) return 0;
  if (c == 0) {
    T1 = T2 = P;
    return 1;
  }
  flt cosa = r / d, sina = sqrt(fix(1.0 - cosa * cosa));
  v = v * (r / d);
  T1 = O + v.rot(cosa, sina);
  T2 = O + v.rot(cosa, -sina);
  return 2;
}

// 求两圆公切线，返回每条公切线上的两点 (P, Q)（重合返回空数组），O(1)
// 注：非退化时 P 在圆 A 上，Q 在圆 B 上；两圆相切时 P 为切点、PQ 为切线方向
std::vector<std::pair<point, point>> TangentCircleCircle(const point& A, flt ra,
                                                         const point& B,
                                                         flt rb) {
  std::vector<std::pair<point, point>> res;
  point AB = B - A;
  flt d = AB.norm();
  if (sgn(d) == 0 && sgn(ra - rb) == 0) return res;
  if (sgn(d - fabs(ra - rb)) < 0) return res;
  point u = AB / d;
  if (sgn(d - fabs(ra - rb)) == 0) {
    point P = (ra > rb) ? A + u * ra : A - u * ra;
    res.push_back({P, P + ~u});
    return res;
  }
  flt cosa = (ra - rb) / d, sina = sqrt(fix(1.0 - cosa * cosa));
  for (int sg : {1, -1}) {
    point v = u.rot(cosa, sg * sina);
    res.push_back({A + v * ra, B + v * rb});
  }
  int c = sgn(d - (ra + rb));
  if (c == 0) {
    point P = A + u * ra;
    res.push_back({P, P + ~u});
  } else if (c > 0) {
    cosa = (ra + rb) / d, sina = sqrt(fix(1.0 - cosa * cosa));
    for (int sg : {1, -1}) {
      point v = u.rot(cosa, sg * sina);
      res.push_back({A + v * ra, B - v * rb});
    }
  }
  return res;
}

// 求圆 (O, r) 与三角形 OAB 的有向面积交，O(1)
flt CircleTriArea(const point& O, flt r, const point& A, const point& B) {
  point a = A - O, b = B - O;
  if (sgn(a.det(b)) == 0) return 0;
  if (sgn(a.norm() - r) <= 0 && sgn(b.norm() - r) <= 0)
    return 0.5 * a.det(b);
  point d = b - a;
  flt A_q = d.norm2(), B_q = a.dot(d), C_q = a.norm2() - r * r;
  flt delta = B_q * B_q - A_q * C_q;
  if (sgn(delta) <= 0) {
    return 0.5 * r * r * atan2(a.det(b), a.dot(b));
  }
  flt sq = sqrt(fix(delta));
  flt t1 = std::min((flt)1.0, std::max((flt)0.0, (-B_q - sq) / A_q));
  flt t2 = std::min((flt)1.0, std::max((flt)0.0, (-B_q + sq) / A_q));
  point p1 = a + d * t1, p2 = a + d * t2;
  return 0.5 * r * r * atan2(a.det(p1), a.dot(p1)) + 0.5 * p1.det(p2) +
         0.5 * r * r * atan2(p2.det(b), p2.dot(b));
}

// 求圆 (O, r) 与简单多边形 poly 的面积交，O(n)
flt CirclePolyArea(const point& O, flt r, const poly_t& poly) {
  flt ans = 0;
  int n = (int)poly.size();
  for (int i = 0; i < n; ++i) {
    ans += CircleTriArea(O, r, poly[i], poly[(i + 1) % n]);
  }
  return fabs(ans);
}

// 最小圆覆盖 (Welzl 算法)，返回 {圆心, 半径}，期望时间复杂度 O(n)
std::pair<point, flt> MinEnclosingCircle(poly_t pts) {
  if (pts.empty()) return {point(), 0};
  std::mt19937 rng(1337);
  std::shuffle(pts.begin(), pts.end(), rng);
  point O = pts[0];
  flt r = 0;
  for (int i = 1; i < (int)pts.size(); ++i) {
    if (sgn((pts[i] - O).norm() - r) > 0) {
      O = pts[i], r = 0;
      for (int j = 0; j < i; ++j) {
        if (sgn((pts[j] - O).norm() - r) > 0) {
          O = (pts[i] + pts[j]) * 0.5;
          r = (pts[i] - O).norm();
          for (int k = 0; k < j; ++k) {
            if (sgn((pts[k] - O).norm() - r) > 0) {
              O = Circumcenter(pts[i], pts[j], pts[k]);
              r = (pts[i] - O).norm();
            }
          }
        }
      }
    }
  }
  return {O, r};
}

/****************************** 3. 多边形基础操作 ******************************/

// 多边形有向面积（逆时针为正，顺时针为负），O(n)
flt PolySignedArea(const poly_t& p) {
  flt res = 0;
  int n = (int)p.size();
  for (int i = 0; i < n; ++i) res += p[i].det(p[(i + 1) % n]);
  return res * 0.5;
}

// 多边形面积，O(n)
flt PolyArea(const poly_t& p) { return fabs(PolySignedArea(p)); }

// 多边形周长，O(n)
flt PolyPerimeter(const poly_t& p) {
  flt res = 0;
  int n = (int)p.size();
  for (int i = 0; i < n; ++i) res += (p[(i + 1) % n] - p[i]).norm();
  return res;
}

// 多边形重心（面积非零时有效），O(n)
point PolyCentroid(const poly_t& p) {
  point res(0, 0);
  flt area2 = 0;
  int n = (int)p.size();
  for (int i = 0; i < n; ++i) {
    const point &a = p[i], &b = p[(i + 1) % n];
    flt cr = a.det(b);
    res = res + (a + b) * cr;
    area2 += cr;
  }
  return res / (3.0 * area2);
}

// 判断点 O 与任意简单多边形 p 的位置关系（转角法）：2 边上，1 内部，0 外部，O(n)
int PointInPoly(const poly_t& p, const point& O) {
  int wn = 0, n = (int)p.size();
  for (int i = 0; i < n; ++i) {
    const point &a = p[i], &b = p[(i + 1) % n];
    if (OnSeg(a, b, O)) return 2;
    int k = sgn((b - a).det(O - a));
    int d1 = sgn(a.y - O.y), d2 = sgn(b.y - O.y);
    if (k > 0 && d1 <= 0 && d2 > 0) ++wn;
    if (k < 0 && d2 <= 0 && d1 > 0) --wn;
  }
  return wn != 0;
}

// 判断点 O 与严格凸多边形 p（逆时针序）的位置关系（二分法）：2 边上，1 内部，0 外部，O(log n)
int PointInConvex(const poly_t& p, const point& O) {
  int n = (int)p.size();
  if (n == 0) return 0;
  if (n == 1) return O == p[0] ? 2 : 0;
  if (n == 2) return OnSeg(p[0], p[1], O) ? 2 : 0;
  int c1 = sgn((p[1] - p[0]).det(O - p[0]));
  int c2 = sgn((p[n - 1] - p[0]).det(O - p[0]));
  if (c1 < 0 || c2 > 0) return 0;
  if (c1 == 0) return OnSeg(p[0], p[1], O) ? 2 : 0;
  if (c2 == 0) return OnSeg(p[0], p[n - 1], O) ? 2 : 0;
  int l = 1, r = n - 2;
  while (l < r) {
    int mid = (l + r + 1) >> 1;
    if (sgn((p[mid] - p[0]).det(O - p[0])) >= 0)
      l = mid;
    else
      r = mid - 1;
  }
  int c = sgn((p[l + 1] - p[l]).det(O - p[l]));
  if (c < 0) return 0;
  if (c == 0) return 2;
  return 1;
}

// 有向直线 A -> B 切割凸多边形（保留直线左侧部分），O(n)
poly_t ConvexCut(const poly_t& p, const point& A, const point& B) {
  poly_t res;
  int n = (int)p.size();
  for (int i = 0; i < n; ++i) {
    const point &u = p[i], &v = p[(i + 1) % n];
    int s1 = sgn((B - A).det(u - A));
    int s2 = sgn((B - A).det(v - A));
    if (s1 >= 0) res.push_back(u);
    if (s1 * s2 < 0) {
      point inter;
      LineInter(A, B, u, v, inter);
      res.push_back(inter);
    }
  }
  return res;
}

/****************************** 4. 凸包与旋转卡壳 ******************************/

// Andrew 算法求凸包（逆时针序；<= 0 去除边上共线点，改为 < 0 则保留），O(n log n)
poly_t ConvexHull(poly_t pts) {
  std::sort(pts.begin(), pts.end());
  pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
  int n = (int)pts.size();
  if (n <= 2) return pts;
  poly_t res(2 * n);
  int k = 0;
  for (int i = 0; i < n; ++i) {
    while (k >= 2 && sgn((res[k - 1] - res[k - 2]).det(pts[i] - res[k - 2])) <= 0)
      --k;
    res[k++] = pts[i];
  }
  for (int i = n - 2, t = k + 1; i >= 0; --i) {
    while (k >= t && sgn((res[k - 1] - res[k - 2]).det(pts[i] - res[k - 2])) <= 0)
      --k;
    res[k++] = pts[i];
  }
  res.resize(k - 1);
  return res;
}

// 旋转卡壳求凸包直径（最远点对距离），输入需为逆时针凸包，O(n)
flt ConvexDiameter(const poly_t& p) {
  int n = (int)p.size();
  if (n <= 1) return 0;
  if (n == 2) return (p[0] - p[1]).norm();
  flt ans = 0;
  for (int i = 0, j = 1; i < n; ++i) {
    int ni = (i + 1) % n;
    while (sgn((p[ni] - p[i]).det(p[(j + 1) % n] - p[j])) > 0) {
      j = (j + 1) % n;
    }
    ans = std::max(ans, (p[i] - p[j]).norm2());
    ans = std::max(ans, (p[ni] - p[j]).norm2());
  }
  return sqrt(ans);
}

// 旋转卡壳求凸包最小矩形面积覆盖，输入需为逆时针凸包（点数 >= 3），O(n)
flt MinBoundingRect(const poly_t& p) {
  int n = (int)p.size();
  if (n < 3) return 0;
  flt ans = inf;
  for (int i = 0, j = 1, r = 1, l = 0; i < n; ++i) {
    int ni = (i + 1) % n;
    point e = (p[ni] - p[i]).trunc();
    while (sgn(e.det(p[(j + 1) % n] - p[j])) > 0) j = (j + 1) % n;
    while (sgn(e.dot(p[(r + 1) % n] - p[r])) > 0) r = (r + 1) % n;
    if (i == 0) l = j;
    while (sgn(e.dot(p[(l + 1) % n] - p[l])) < 0) l = (l + 1) % n;
    flt h = e.det(p[j] - p[i]);
    flt w = e.dot(p[r] - p[l]);
    ans = std::min(ans, h * w);
  }
  return ans;
}

// 闵可夫斯基和（两逆时针凸包 A, B 的矢量和凸包，常用于两凸包最近距离），O(n + m)
poly_t MinkowskiSum(poly_t A, poly_t B) {
  if (A.empty() || B.empty()) return {};
  auto reorder = [](poly_t& p) {
    int idx = 0;
    for (int i = 1; i < (int)p.size(); ++i) {
      if (cmp(p[i].y, p[idx].y) < 0 ||
          (cmp(p[i].y, p[idx].y) == 0 && cmp(p[i].x, p[idx].x) < 0))
        idx = i;
    }
    std::rotate(p.begin(), p.begin() + idx, p.end());
  };
  reorder(A);
  reorder(B);
  int n = (int)A.size(), m = (int)B.size();
  poly_t e1(n), e2(m);
  for (int i = 0; i < n; ++i) e1[i] = A[(i + 1) % n] - A[i];
  for (int i = 0; i < m; ++i) e2[i] = B[(i + 1) % m] - B[i];
  poly_t res;
  point cur = A[0] + B[0];
  res.push_back(cur);
  int i = 0, j = 0;
  while (i < n || j < m) {
    if (i == n)
      cur = cur + e2[j++];
    else if (j == m)
      cur = cur + e1[i++];
    else {
      int qa = quad(e1[i]), qb = quad(e2[j]);
      if (qa != qb)
        cur = cur + (qa < qb ? e1[i++] : e2[j++]);
      else {
        int d = sgn(e1[i].det(e2[j]));
        if (d > 0)
          cur = cur + e1[i++];
        else if (d < 0)
          cur = cur + e2[j++];
        else
          cur = cur + e1[i++] + e2[j++];
      }
    }
    if (i < n || j < m) res.push_back(cur);
  }
  return res;
}

/****************************** 5. 半平面交 ******************************/

struct HalfPlane {
  point p, v;  // 直线上的点 p 与方向向量 v，代表射线左侧（含边界）
  HalfPlane() {}
  HalfPlane(const point& p, const point& v) : p(p), v(v) {}
  bool OnLeft(const point& O) const { return sgn(v.det(O - p)) >= 0; }
  // 按极角逆时针排序；极角相同时更靠左（约束更紧）的排前面
  bool operator<(const HalfPlane& rhs) const {
    int qa = quad(v), qb = quad(rhs.v);
    if (qa != qb) return qa < qb;
    int d = sgn(v.det(rhs.v));
    if (d != 0) return d > 0;
    return sgn(v.det(rhs.p - p)) < 0;
  }
};

// S&I 算法求半平面交，返回逆时针凸多边形顶点集（交集为空返回空集），O(n log n)
// 注意：若区域可能无界，调用前需先加 4 条超大包围盒半平面
poly_t HalfPlaneInter(std::vector<HalfPlane> hp) {
  std::sort(hp.begin(), hp.end());
  int m = 0;
  for (int i = 0; i < (int)hp.size(); ++i) {
    if (m > 0 && sgn(hp[i].v.det(hp[m - 1].v)) == 0 &&
        sgn(hp[i].v.dot(hp[m - 1].v)) > 0) {
      continue;
    }
    hp[m++] = hp[i];
  }
  hp.resize(m);
  auto inter = [](const HalfPlane& a, const HalfPlane& b) {
    point P;
    LineInter(a.p, a.p + a.v, b.p, b.p + b.v, P);
    return P;
  };
  std::deque<HalfPlane> q;
  for (int i = 0; i < m; ++i) {
    while (q.size() > 1 && !hp[i].OnLeft(inter(q.back(), q[q.size() - 2])))
      q.pop_back();
    while (q.size() > 1 && !hp[i].OnLeft(inter(q.front(), q[1])))
      q.pop_front();
    if (!q.empty() && sgn(q.back().v.det(hp[i].v)) == 0) return {};
    q.push_back(hp[i]);
  }
  while (q.size() > 2 && !q.front().OnLeft(inter(q.back(), q[q.size() - 2])))
    q.pop_back();
  while (q.size() > 2 && !q.back().OnLeft(inter(q.front(), q[1])))
    q.pop_front();
  if (q.size() < 3) return {};
  poly_t res;
  for (int i = 0; i < (int)q.size(); ++i) {
    res.push_back(inter(q[i], q[(i + 1) % q.size()]));
  }
  return res;
}

/****************************** 6. 平面最近点对 ******************************/

// 分治法求平面最近点对（返回最小欧氏距离，点数 < 2 返回 inf），O(n log n)
flt ClosestPair(poly_t pts) {
  if (pts.size() < 2) return inf;
  std::sort(pts.begin(), pts.end());
  poly_t buf(pts.size()), strip(pts.size());
  auto solve = [&](auto& self, int l, int r) -> flt {
    if (r - l <= 1) return inf;
    int mid = (l + r) >> 1;
    flt midx = pts[mid].x;
    flt d = std::min(self(self, l, mid), self(self, mid, r));
    int p1 = l, p2 = mid, k = l;
    while (p1 < mid && p2 < r) {
      buf[k++] = (pts[p1].y < pts[p2].y) ? pts[p1++] : pts[p2++];
    }
    while (p1 < mid) buf[k++] = pts[p1++];
    while (p2 < r) buf[k++] = pts[p2++];
    for (int i = l; i < r; ++i) pts[i] = buf[i];
    int cnt = 0;
    for (int i = l; i < r; ++i) {
      if (fabs(pts[i].x - midx) < d) strip[cnt++] = pts[i];
    }
    for (int i = 0; i < cnt; ++i) {
      for (int j = i + 1; j < cnt && strip[j].y - strip[i].y < d; ++j) {
        d = std::min(d, (strip[i] - strip[j]).norm());
      }
    }
    return d;
  };
  return solve(solve, 0, (int)pts.size());
}