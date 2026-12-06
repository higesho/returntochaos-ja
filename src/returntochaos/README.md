# リターン・トゥ・カオス 日本語化 ddraw.dll・winspool.drv のソース

Return to Chaos（V0.49）の文字表示を日本語にする `ddraw.dll`、エディタ（RTCEditor.exe）の表示を日本語にする `winspool.drv` と、その組み立てに使う道具です。

- `src/` … ddraw.dll 本体（C）。Visual Studio 2022 の x86 ツールで `src\build.bat` を実行すると `build\ddraw.dll` ができます。`src\build.bat test` は試験用の版（`build\test\ddraw.dll`、配布しません）を作ります。
- `src/editor/` … winspool.drv 本体（C）。`src\editor\build.bat` で `build\winspool.drv`、`src\editor\build.bat test` で試験用の版（`build\test\winspool.drv`、配布しません）ができます。`wsproxy.c` と `winspool.def` は `tools/gen_winspool.py` で作ったものです。
- `tools/` … Python の道具。`extract.py` で原作の文章を集め、`merge.py` で訳の表をまとめて検査し、`make_data.py` で DLL に入れるデータ（訳の表と字の形）を作ります。`make_zip.py` は配布用の zip を作ります。
  エディタ用は、`edres.py` でエディタの資源（ダイアログ・メニュー・文字列表）の文を集め、`edchunk.py` で訳す単位に分け（エディタのプログラムの中の文の一覧 `work/editor/code2.json` も使います）、`edmerge.py` で訳の表をまとめて検査し、`make_data.py --editor` で DLL に入れるデータを作ります。
  `rtcdat.py` はゲームのデータの暗号を解く道具、`dis.py`・`mem.py` は解析用、`win.py` は試験用の起動・操作の道具（試験用の版を使います。`-e` を付けるとエディタ用）です。

道具の中のゲームの場所は、各自の環境に合わせて書き換えてください。

必要なもの: Python 3（Pillow、pefile、capstone）、東雲フォントの BDF（shnmk12b.bdf）、訳の表（このリポジトリには入っていません）。
原作のファイル（RTC.exe、RTCEditor.exe、Data フォルダ、Modules フォルダ）は各自で用意してください。
