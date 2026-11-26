# リターン・トゥ・カオス 日本語化 ddraw.dll のソース

Return to Chaos（V0.49）の文字表示を日本語にする `ddraw.dll` と、その組み立てに使う道具です。

- `src/` … ddraw.dll 本体（C）。Visual Studio 2022 の x86 ツールで `src\build.bat` を実行すると `build\ddraw.dll` ができます。`src\build.bat test` は試験用の版（`build\test\ddraw.dll`、配布しません）を作ります。
- `tools/` … Python の道具。`extract.py` で原作の文章を集め、`merge.py` で訳の表をまとめて検査し、`make_data.py` で DLL に入れるデータ（訳の表と字の形）を作ります。`make_zip.py` は配布用の zip を作ります。
  `rtcdat.py` はゲームのデータの暗号を解く道具、`dis.py`・`mem.py` は解析用、`win.py` は試験用の起動・操作の道具（試験用の版を使います）です。

道具の中のゲームの場所は、各自の環境に合わせて書き換えてください。

必要なもの: Python 3（Pillow、pefile、capstone）、東雲フォントの BDF（shnmk12b.bdf）、訳の表（このリポジトリには入っていません）。
原作のファイル（RTC.exe、Data フォルダ、Modules フォルダ）は各自で用意してください。
