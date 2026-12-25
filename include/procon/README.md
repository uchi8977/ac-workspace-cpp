# 競技プログラミング用ヘッダー

`include/procon` の公開 API を追加・変更したら、対応する表の引数・戻り値・計算量・使用例も更新する。

表の計算量は時間と領域の順。固定幅整数の算術・比較を定数時間とする。領域は各操作で追加されるメモリを示し、構築したデータも含める。

## `util.hpp`

`#include <procon/util.hpp>` で読み込む。

| 関数 | 引数・条件 | 戻り値・動作 | 使用例 | 時間 / 領域 |
| --- | --- | --- | --- | --- |
| `isqrt(n)` | `n` は非負の `long long`。負なら `std::domain_error`。 | `n` の平方根を切り捨てた `long long`。 | `isqrt(10)` → `3` | $O(\log(b+2))$ / $O(\log(b+2))$ |
| `ipow(base, exponent)` | `base` と `exponent` は `long long`。指数が負なら `std::domain_error`。 | `base` の `exponent` 乗。指数が `0` なら `1`。結果が `long long` の範囲外なら `std::overflow_error`。 | `ipow(-2, 3)` → `-8` | $O(\log(e+2))$ / $O(1)$ |
| `enumerate_primes(n)` | `n` は上限を表す `long long`。 | `n` 以下の素数を昇順に並べた `std::vector<long long>`。`n < 2` なら空。 | `enumerate_primes(10)` → `{2, 3, 5, 7}` | $O(E(n))$ / $O(B+\sqrt n)$ |
| `prime_factorize(n)` | `n` は正の `long long`。`n <= 0` なら `std::domain_error`。 | `(素因数, 指数)` の組を素因数の昇順で返す。型は `std::vector<std::pair<long long, int>>`。`n == 1` なら空。 | `prime_factorize(72)` → `{{2, 3}, {3, 2}}` | $O(1+fb+T_{\mathrm{split}})$ / $O(1+f)$ |
| `ncr_mod(n, r, m)` | すべて `long long`。`n` は全体の個数、`r` は選ぶ個数、`m` は法。`n < 0` または `m <= 0` なら `std::domain_error`。 | 組合せ数を `m` で割った余りを `long long` で返す。合成数の法に対応し、`r < 0`、`r > n`、`m == 1` のいずれかなら `0`。 | `ncr_mod(6, 2, 8)` → `7` | $O(E(k))$ / $O(B+k)$ |
| `ncr_mod<Mint>(n, r)` | `n` と `r` は整数版と同じ。`Mint` には ACL の `static_modint` や `dynamic_modint` を指定できる。 | `Mint::mod()` を法として計算し、`Mint` を返す。 | `ncr_mod<atcoder::modint998244353>(6, 2).val()` → `15` | $O(E(k))$ / $O(B+k)$ |
| `ncr_mod(n, r)` | `n` と `r` は同じ `modint` 型 `Mint`。 | `n.val()` と `r.val()` を組合せの引数に使い、`Mint` を返す。 | `ncr_mod(fixed_mint(6), fixed_mint(2)).val()` → `15` | $O(E(k))$ / $O(B+k)$ |
| `NcrMod(max_n, m)` | `max_n` と `m` は `long long`。`max_n < 0` または `m <= 0` なら `std::domain_error`。 | 同じ法 `m` で繰り返し使うために、`n <= max_n` の範囲を前計算する。合成数の法にも対応する。 | `const NcrMod comb(100, 8);` | $O(1+N+A+\log m)$ / $O(1+N+A)$ |
| `comb(n, r)` | `comb` は `NcrMod`。`n` と `r` は `long long`。`n < 0` なら `std::domain_error`、`n > max_n` なら `std::out_of_range`。 | 組合せ数を構築時の法で割った余りを `long long` で返す。`r < 0`、`r > n`、`m == 1` のいずれかなら `0`。 | `comb(6, 2)` → `7` | $O(1+d)$ / $O(1)$ |
| `isqrt_aux(shift, n)` | `isqrt` が渡すシフト量 `shift` は `int`、`n` は正の `long long`。 | `isqrt` の内部で使う平方根の近似値。 | 整数平方根を求めるときは `isqrt(n)` を呼ぶ。 | $O(\log(s+2))$ / $O(\log(s+2))$ |

- $b$ は $n$ のビット長、$e$ は指数、$s$ はシフト量。$f$ は重複込みの素因数の個数で、$T_{\mathrm{split}}$ は因数を探す処理に実際にかかった時間の合計。
- $B=32768$ は区間ふるいで一度に扱う奇数の個数、$\pi(x)$ は $x$ 以下の素数の個数。素数列挙の時間の上界 $E(x)$ には、倍数を除く処理と、各ブロックで使う素数を走査する処理が含まれる。戻り値の素数列には別途 $O(1+\pi(n))$ の領域を使う。$n<2$ なら時間・領域ともに $O(1)$。

$$
E(x)=1+x\log_2\log_2(x+4)+
\left\lceil\frac{x}{2B}\right\rceil\pi(\sqrt{x}) \qquad (x\ge 0)
$$

- $k=\min(r,n-r)$。`modint` を引数に取る版では $n$ と $r$ に `.val()` の結果を使う。$r$ が範囲外、$m=1$、または $k\le1$ で早期終了する場合は時間・領域ともに $O(1)$。
- $N$ は前計算する $n$ の上限、$P$ は $N$ 以下にある法 $m$ の異なる素因数の集合、$d$ はその個数、$A=\sum_{p\in P}\lfloor N/p\rfloor$。$m>N$ が素数なら $A=d=0$ で、前計算は時間 $O(1+N+\log m)$、各呼び出しは時間 $O(1)$。$m=1$ の場合は前計算と呼び出しの時間・領域がいずれも $O(1)$。

法が `8` のとき、`Mint(10)` を渡すと `.val()` の `2` が使われる。元の整数 `10` を組合せの引数にする場合は `ncr_mod<Mint>(10, r)` を使う。

```cpp
#include <procon/util.hpp>
#include <atcoder/modint>
#include <cassert>

int main() {
    using fixed_mint = atcoder::modint998244353;
    assert(ncr_mod(fixed_mint(6), fixed_mint(2)).val() == 15);

    using dynamic_mint = atcoder::modint;
    dynamic_mint::set_mod(8);
    assert(ncr_mod(dynamic_mint(6), dynamic_mint(2)).val() == 7);
    assert(ncr_mod<dynamic_mint>(10, 2).val() == 5);

    const NcrMod comb(100, dynamic_mint::mod());
    assert(comb(6, 2) == 7);
    assert(dynamic_mint(comb(10, 2)).val() == 5);
}
```

`NcrMod` の結果を `modint` に変換するときは、構築時と同じ法を使う。

## `interval_set.hpp`

`#include <procon/interval_set.hpp>` で読み込む。`IntervalSet<T, VAL>` は値付きの半開区間 `[l, r)` を管理する。`T` は座標型、`VAL` は値の型で、省略時は `long long`。隣り合う区間の値が等しければ一つに結合する。区間を渡す操作では `l <= r` が前提。

| API | 引数・条件 | 戻り値・動作 | 使用例 | 時間 / 領域 |
| --- | --- | --- | --- | --- |
| `IntervalSet(default_value = VAL())` | `default_value` は未登録の座標に対して返す値。 | 空の区間集合を作る。 | `IntervalSet<int> s(-1);` | $O(1)$ / $O(1)$ |
| `IntervalSet(v, default_value = VAL())` | `v` は `std::vector<VAL>`。添字 `i` が座標 `i` に対応する。 | `[0, v.size())` を `v` の値で初期化し、同値の連続部分をまとめる。 | `IntervalSet<int> s(std::vector<long long>{3, 3, 5});` | $O(1+a)$ / $O(1+j)$ |
| `begin()` / `end()` | なし。 | 先頭／末尾の次を示す `const_iterator`。区間は左端の昇順。 | `for (const auto& node : s)` | $O(1)$ / $O(1)$ |
| `get(p)` | `p` は座標。 | `p` を含む区間への `const_iterator`。該当区間がなければ `end()`。 | `auto it = s.get(3);` | $O(\log(j+2))$ / $O(1)$ |
| `lower_bound(p)` | `p` は検索の起点。 | `p` を含む区間か、その右にある最初の区間への `const_iterator`。どちらもなければ `end()`。 | `auto it = s.lower_bound(1);` | $O(\log(j+2))$ / $O(1)$ |
| `covered(p)` | `p` は座標。 | `p` が登録済みの区間に含まれれば `true`。 | `s.covered(3)` | $O(\log(j+2))$ / $O(1)$ |
| `covered(l, r)` | `l` と `r` は両端。 | `[l, r)` 全体が一つの登録済み区間に収まれば `true`。空区間も `true`。 | `s.covered(2, 5)` | $O(\log(j+2))$ / $O(1)$ |
| `same(p, q)` | `p` と `q` は座標。 | 二点が同じ登録済み区間に含まれれば `true`。 | `s.same(2, 4)` | $O(\log(j+2))$ / $O(1)$ |
| `get_val(p)` / `operator[](p)` | `p` は座標。 | `p` の値を `VAL` で返す。`p` が未登録なら `identity`。 | `s.get_val(3)` または `s[3]` | $O(\log(j+2))$ / $O(1)$ |
| `get_mex(p = 0)` | `p` は探索開始位置。 | `p` 以降で最初の未登録座標。`p` が未登録なら `p` 自身。 | `s.get_mex(2)` | $O(\log(j+2)+h)$ / $O(1)$ |
| `update(l, r, val[, add, del])` | `l` と `r` は両端。`val` は設定する値。 | `[l, r)` を `val` で上書きする。戻り値は `void`。 | `s.update(2, 5, 7);` | $O(\log(j+2)+k+T_{\mathrm{cb}})$ / $O(1)$ |
| `insert(l, r[, add, del])` | `l` と `r` は両端。 | `[l, r)` を `VAL()` で上書きする。戻り値は `void`。 | `s.insert(5, 7);` | $O(\log(j+2)+k+T_{\mathrm{cb}})$ / $O(1)$ |
| `erase(l, r[, add, del])` | `l` と `r` は両端。 | `[l, r)` の登録を解除する。戻り値は `void`。 | `s.erase(3, 4);` | $O(\log(j+2)+k+T_{\mathrm{cb}})$ / $O(1)$ |
| `Node(l, r, val)` | `l` と `r` は両端。`val` は値。 | 区間一つを表し、`l`、`r`、`val` をメンバーとして持つ。比較は左端、次に右端の順。 | `it->l`、`it->r`、`it->val` | $O(1)$ / $O(1)$ |
| `identity` / `S` | データメンバー。 | `identity` は未登録時の値。`S` は区間を保持する `std::set`。 | `s.identity`、`s.S.size()` | $O(1)$ / $O(1)$ |
| `operator<<` | ストリームと `IntervalSet` または `Node`。 | 区間を `([l, r): val)` の形式で出力する。 | `std::cout << s;` または `std::cout << *it;` | $O(1+L)$ / $O(1)$ |

- $a$ は入力ベクトルの要素数、$j$ は保持する区間数。検索・更新では操作前の区間数、ベクトルから構築するときの領域では構築後の区間数を使う。座標と値の比較・コピーは定数時間とする。
- $h$ は `get_mex` がたどる隣接区間数、$k$ は更新で取り除く既存区間数、$T_{\mathrm{cb}}$ はコールバックにかかる時間の合計。更新の時間は、位置を指定した削除とヒント付き挿入の償却計算量に基づく。空区間の更新は $O(1)$。
- $L$ はストリームへの出力文字数。値の文字列化と書き込みにかかる時間が文字数に比例する場合の計算量を示す。

更新系の `add` と `del` は省略するか、両方を渡す。各コールバックは `(l, r, val)` を受け取る。`del` は消える元の区間全体に対して呼ばれ、`add` は分割で残る区間や結合後の区間など、新たに登録される区間に対して呼ばれる。空区間の更新ではどちらも呼ばれない。

```cpp
#include <procon/interval_set.hpp>
#include <cassert>

int main() {
    IntervalSet<int> s(-1);
    s.update(2, 5, 7);
    s.insert(5, 7);
    assert(s[1] == -1);
    assert(s[5] == 0);
    assert(s.get_mex(2) == 7);

    s.erase(3, 4);
    assert(!s.covered(3));
    assert(s[4] == 7);
}
```

## `fraction.hpp`

`#include "procon/fraction.hpp"` で読み込む。この指定なら `sub` の `oj-bundle` がヘッダーを提出コードに展開する。`Fraction` は既約分数を `long long` の分子・分母で保持する。分母は常に正で、ゼロは `0/1` になる。四則演算の中間値と大小比較の交差積には `__int128` を使う。

| API | 引数・条件 | 戻り値・動作 | 使用例 | 時間 / 領域 |
| --- | --- | --- | --- | --- |
| `Fraction()` / `Fraction(n)` | `n` は `long long`。 | `0/1` または `n/1`。 | `Fraction{3}` → `3/1` | $O(1)$ / $O(1)$ |
| `Fraction(n, d)` | `n` と `d` は `long long`。`d == 0` なら `std::domain_error`。 | `n/d` を約分して分母を正にする。約分・符号調整後の分子か分母が範囲外なら `std::overflow_error`。 | `Fraction{2, -4}` → `-1/2` | $O(\log(D+2))$ / $O(1)$ |
| `numerator()` / `denominator()` | なし。 | 既約分数の分子・分母を `long long` で返す。 | `Fraction{2, 4}.denominator()` → `2` | $O(1)$ / $O(1)$ |
| `==`, `!=`, `<`, `<=`, `>`, `>=`, `<=>` | 両辺は `Fraction`。 | 分数の値を厳密に比較する。通常の比較は `bool`、`<=>` は `std::strong_ordering`。 | `Fraction{1, 3} < Fraction{1, 2}` → `true` | $O(1)$ / $O(1)$ |
| `-a` | `a` は `Fraction`。 | 符号を反転した `Fraction`。分子が範囲外なら `std::overflow_error`。 | `-Fraction{1, 3}` → `-1/3` | $O(1)$ / $O(1)$ |
| `+`, `-`, `*`, `/` | 両辺は `Fraction`。ゼロ除算は `std::domain_error`。 | 演算結果を `Fraction` で返す。約分・符号調整後の分子か分母が範囲外なら `std::overflow_error`。 | `Fraction{1, 3} + Fraction{1, 6}` → `1/2` | $O(\log(D+2))$ / $O(1)$ |
| `+=`, `-=`, `*=`, `/=` | 両辺は `Fraction`。例外の条件は四則演算と同じ。 | 左辺に演算結果を代入し、`Fraction&` を返す。 | `a += Fraction{1, 6}` | $O(\log(D+2))$ / $O(1)$ |
| `operator<<` | 出力ストリームと `Fraction`。 | `分子/分母` の形式で出力し、ストリームへの参照を返す。 | `std::cout << Fraction{2}` → `2/1` | $O(1+L)$ / $O(1)$ |

- $D$ は約分前の分母の絶対値。$L$ は出力文字数。

```cpp
#include "procon/fraction.hpp"
#include <iostream>

int main() {
    const Fraction a{1, 3};
    const Fraction b{2, 12};
    static_assert(Fraction{1, 3} == Fraction{2, 6});
    std::cout << a + b << '\n';  // 1/2
}
```
