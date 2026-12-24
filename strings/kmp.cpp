

vector<int> makenext(const string& p) {
    int m = p.size();
    // nxt[i] 表示 p[0..i] 的最长相等真前后缀长度
    vector<int> nxt(m);
    for (int i = 1, j = 0; i < m; i++) {
        while (j > 0 && p[i] != p[j]) j = nxt[j - 1];
        if (p[i] == p[j]) j++;
        nxt[i] = j;
    }
    return nxt;
}

// 时间复杂度：O(n + m)，n 为文本串 t 的长度，m 为模式串 p 的长度
// 返回模式串 p 在文本串 t 中所有匹配的起始下标（0-idx），overlap 控制是否允许重叠
vector<int> kmp(const string& t, const string& p, bool overlap = true) {
    int n = t.size(), m = p.size();
    if (m == 0) return {};
    vector<int> nxt = makenext(p);
    vector<int> pos;
    for (int i = 0, j = 0; i < n; i++) {
        while (j > 0 && t[i] != p[j]) j = nxt[j - 1];
        if (t[i] == p[j]) j++;
        if (j == m) {
            pos.push_back(i - m + 1);
            j = overlap ? nxt[j - 1] : 0;
        }
    }
    return pos;
}