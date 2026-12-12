# sbase for x68k  - A port of suckless unix tools

UNIX系OS向けのツール類である suckless sbase (の一部)を x68k 向けに実装しました。

## ビルド

Makefileを用意しているので、elf2x68k を使用できるビルド環境で make を実行すればビルドできます。HUPAIR対応の設定でビルドしています。
出来上がった *.x をパスの通ったディレクトリにコピーして使用してください。  
ビルドにあたって、以下のソフトウェア（ライブラリ）を使用しています。  
    - 鬼車(正規表現ライブラリ); regex.h および libonig.a  
    - libspawn(子プロセス起動用); spawn.h および libspawn.a  

## 移植したツールについて

ITA TOOLBOX や gnu 系ツールなど、2026年現在でも github や vector 、retropc.net などから入手が容易なツールは移植対象から外しています。

今のところ以下のツールがビルド対象です。  
    ```
    basename, bc, cal, cksum, cmp, dc, dirname, echo, env, expr, false, grep, md5sum,   
    mktemp, nl, od, pathchk, printenv, printf, pwd, seq,   
    sha1sum, sha224sum, sha256sum,sha384sum, sha512sum, sha512-224sum, sha512-256sum,   
    sort, sponge,test, time, true, tsort, uudecode, uuencode, which, xargs  
    ```

## ライセンス
- suckless-sbase自体のライセンスは [LICENSE](./LICENSE)を参照ください  
- 鬼車のライセンスは [COPYING](./COPYING_oniguruma) の記述を参照ください

## 履歴

### r2 → r3
- **ビルド条件の見直し**
  - 以下のコマンド以外hは `-specs=nano.specs` を設定してバイナリサイズを小さくした
    -	`nano.specs`を指定してないコマンド : `printf` , `seq` , `time`
- 以下のコマンドをビルドターゲットに追加
  - bc
    - bc は シャープのCコンパイラの Basic to C Coverter とコマンド名が被っているのでご注意ください。

### r1 → r2
- **Shift_JIS（2バイト文字・ダメ文字）対応の強化**
  - パス解析やエスケープシーケンス、文字列検索・比較処理において、Shift_JIS の2バイト目（`0x5C` 等）を誤認識して誤動作する不具合を修正しました（`basename`, `dirname`, `mktemp`, `sort`, `sponge`, `printf`, `xargs`, `which`, `grep`, `expr`, `nl`）。
- **一時ファイル作成ディレクトリの検索仕様を統一**
  - 一時ファイルを作成するコマンド（`mktemp`, `sponge`）において、環境変数を `TMPDIR` → `TEMP` → `TMP` の順で検索するようにしました。
  - ディレクトリパスにドライブレターや Shift_JIS 文字が含まれる場合や、末尾の区切り文字（`\` / `/`）の有無に関わらず正しく動作するようにしました。
- **CRLF（`CR+LF`）改行コードへの対応**
  - Human68k 標準の `CR+LF` 改行テキストを扱った際に、行末の `CR` によって誤動作する不具合を修正しました（`xargs`, `nl`, `uudecode`）。
- **バイナリファイル入出力の修正**
  - バイナリデータを扱うコマンド（`uuencode`, `uudecode`, `cmp`, `od`, `cksum`, `md5sum`, `sha*sum`）で、ファイルをバイナリモードで開くように修正しました。
- **`uuencode` / `uudecode` の不具合修正**
  - Base64形式（`-m` オプション）でエンコード・デコードする際に、X68000環境でデータが正しく変換されない不具合を修正しました。
  - Human68k標準の改行コード（CR+LF）を含むテキストを正しくデコードできるように改善しました。
  - パイプやリダイレクト経由でデータを受け取った際の動作を安定化しました。
- **日本語（Shift_JIS）を含むデータ処理の安定性向上**
  - `tsort` や `test` などで全角文字や特殊な文字を含むデータを扱った際に誤動作しないよう安全性を高めました。
- **ビルド時の警告（Warning）の解消**
  - コンパイル時に出ていた不要な警告を整理し、よりクリーンにビルドできるよう調整しました。

### r1
- とりあえず一通りビルドしてリリース



以下はオリジナルの README の記述になります  

---

# sbase - suckless unix tools

**sbase** is a collection of unix tools that are inherently portable across UNIX and UNIX-like systems.

The complement of sbase is [ubase](http://suckless.org) which is Linux-specific and provides all the non-portable tools. Together they are intended to form a base system similar to busybox but much smaller and suckless.

## Building

To build sbase, simply type `make`. You may have to fiddle with `config.mk` depending on your system.

You can also build `sbase-box`, which generates a single binary containing all the required tools. You can then symlink the individual tools to `sbase-box` or run:

```sh
make sbase-box-install
```

To run the tools for `sbase-box` directly use:

```sh
sbase-box cmd [args]
```

Ideally you will want to statically link sbase. If you are on Linux we recommend using [musl-libc](http://musl-libc.org).

## Portability

sbase has been compiled on a variety of different operating systems, including Linux, \*BSD, OSX, Haiku, Solaris, SCO OpenServer and others.

Various combinations of operating systems and architectures have also been built.

You can build sbase with `gcc`, `clang`, `tcc`, `nwcc` and `pcc`.

## Status

The following tools are implemented:

### Legend

* `#` — UTF-8 support
* `=` — Implicit UTF-8 support
* `*` — Finished
* `|` — Audited
* `o` — POSIX 2013 compliant
* `x` — Non-POSIX
* `0` — NUL handling
* `()` — Petty flag

### Implemented Tools

| Flags | Utility | Missing |
| :--- | :--- | :--- |
| `0=*\|o` | **basename** | - |
| `0=*\|o` | **cal** | - |
| `0=*\|o` | **cat** | - |
| `0=*\|o` | **chgrp** | - |
| `0=*\|o` | **chmod** | - |
| `0=*\|o` | **chown** | - |
| `0=*\|x` | **chroot** | - |
| `0=*\|o` | **cksum** | - |
| `0=*\|o` | **cmp** | - |
| `0#*\|x` | **cols** | - |
| `0=*\|o` | **comm** | - |
| `0=*\|o` | **cp** | - |
| `0=*\|x` | **cron** | - |
| `0#*\|o` | **cut** | - |
| `0=*\|o` | **date** | - |
| `0=*\|o` | **dd** | - |
| `0=*\|o` | **dirname** | - |
| `0=*\|o` | **du** | - |
| `0=*\|o` | **echo** | - |
| `o` | **ed** | - |
| `0=*\|o` | **env** | - |
| `0#*\|o` | **expand** | - |
| `0#*\|o` | **expr** | - |
| `0=*\|o` | **false** | - |
| `0=` | **find** | - |
| `0=* x` | **flock** | - |
| `0#*\|o` | **fold** | - |
| `0=*\|o` | **getconf** | `-v` |
| `=*\|o` | **grep** | - |
| `0=*\|o` | **head** | - |
| `0=*\|x` | **hostname** | - |
| `0=*\|x` | **install** | - |
| `0=* o` | **join** | - |
| `0=*\|o` | **kill** | - |
| `0=*\|o` | **link** | - |
| `0=*\|o` | **ln** | - |
| `0=*\|o` | **logger** | - |
| `0=*\|o` | **logname** | - |
| `0#* o` | **ls** | `-C`, `-k`, `-m`, `-p`, `-s`, `-x` |
| `* o` | **make** | `-j` |
| `0=*\|x` | **md5sum** | - |
| `0=*\|o` | **mkdir** | - |
| `0=*\|o` | **mkfifo** | - |
| `0=*\|x` | **mknod** | - |
| `0=*\|x` | **mktemp** | - |
| `0=*\|o` | **mv** | `-i` |
| `0=*\|o` | **nice** | - |
| `0#*\|o` | **nl** | - |
| `0=*\|o` | **nohup** | - |
| `0=*\|o` | **od** | - |
| `#*\|o` | **paste** | - |
| `0#* o` | **pathchk** | - |
| `0=*\|x` | **printenv** | - |
| `0#*\|o` | **printf** | - |
| `0=*\|o` | **pwd** | - |
| `0=*\|x` | **readlink** | - |
| `0=*\|o` | **renice** | - |
| `0#* x` | **rev** | - |
| `0=*\|o` | **rm** | - |
| `0=*\|o` | **rmdir** | - |
| `#` | **sed** | - |
| `0=*\|x` | **seq** | - |
| `0=*\|x` | **setsid** | - |
| `0=*\|x` | **sha1sum** | - |
| `0=* x` | **sha224sum** | - |
| `0=*\|x` | **sha256sum** | - |
| `0=* x` | **sha384sum** | - |
| `0=*\|x` | **sha512sum** | - |
| `0=* x` | **sha512-224sum** | - |
| `0=* x` | **sha512-256sum** | - |
| `0=*\|o` | **sleep** | - |
| `0#*\|o` | **sort** | - |
| `0=*\|o` | **split** | - |
| `0=*\|x` | **sponge** | - |
| `0#*\|o` | **strings** | - |
| `0=*\|x` | **sync** | - |
| `0=*\|o` | **tail** | - |
| `0=*\|x` | **tar** | - |
| `0=*\|o` | **tee** | - |
| `0=*\|o` | **test** | - |
| `0=*\|x` | **tftp** | - |
| `0=*\|o` | **time** | - |
| `0=*\|o` | **touch** | - |
| `0#*\|o` | **tr** | - |
| `0=*\|o` | **true** | - |
| `0=* o` | **tsort** | - |
| `0=*\|o` | **tty** | - |
| `0=*\|o` | **uname** | - |
| `0#*\|o` | **unexpand** | - |
| `0=*\|o` | **uniq** | - |
| `0=*\|o` | **unlink** | - |
| `0=*\|o` | **uudecode** | - |
| `0=*\|o` | **uuencode** | - |
| `0#*\|o` | **wc** | - |
| `0=*\|x` | **which** | - |
| `0=*\|x` | **whoami** | - |
| `0=*\|o` | **xargs** | - |
| `0=*\|x` | **yes** | - |