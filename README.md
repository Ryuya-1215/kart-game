# Kart Art Lab / Phase 1

assets/ にゲーム用JPEG 15枚、previews/ に各材質の3×3と昼・夕の平面計15枚を収録。overview.jpg は一覧。全テクスチャは数式と固定シードから生成。写真・外部素材の入力は不要。確認用一覧のラベルのみシステムフォントを使用。

## ビルドと実行

Linux または WSL、C++17対応g++、make、Python 3.9以上、Pillowを使用。Debian系では build-essential python3 python3-pil を用意。シェルで展開先から実行する。

~~~sh
cd tool
make
python3 render.py materials/*.json --out output
~~~

単体試作は次の1コマンド。--size は512、1024、2048（既定）。出力先が同じ場合は同名の画像と measurements.csv を上書きする。

~~~sh
python3 render.py materials/asphalt.json --size 512 --out test
~~~

OpenMPなしの環境では make OMP= を使う。任意の一覧・境界検査は python3-numpy と fonts-dejavu-core を追加して python3 check.py output を実行。生成本体には不要。

## 調整と拡張

JSONをコピーしてファイル名を変えると出力名も変わる。type は5種の生成関数の選択。seed は整数、meters は辺長m、rgb はsRGB基準色、roughness は粗さの中心値（0〜1）。relief は凹凸の倍率、detail は粒状成分の倍率。weather は順に道路の摩耗、雨だれ、苔、雪の汚れ、砂の起伏の倍率。各倍率は1を基準に0〜1.3程度で調整する。frequency は整数で骨材の密度、雨筋の密度、石の段数、雪層の密度、風紋の基本本数を表す。

render.py はJSON解析とJPEG入出力を担当。surface.cpp の sample が周期1の座標から照明なしの色、高さmm、粗さを返す。木材等の拡張時は render.py の kinds 末尾に種類を追加し、sample の砂丘を明示的に kind==4 にして分岐を追加する。周期ノイズ P::n と P::f、境界を巻き戻す中心差分、法線の正規化、プレビューを共用可能。JPEGは品質92から開始し、3,000,000バイト超過時のみ2ずつ86まで下げる。全納品素材は品質92。法線は4:4:4。

## 組み込みメモ

basecolor は sRGB、normal と roughness は NoColorSpace。OpenGL +Y、通常のTextureLoaderの上下反転を想定。粗さは単チャンネルで白ほど粗い。両軸RepeatWrapping。メートル単位UVの場合は両軸の repeat を辺長の逆数にする。

- asphalt は4m。現行の #c9c9c9 乗算前の値を計測。既存の4m設定を維持。
- concrete は3mを法線の基準とし、現行の0.8〜6mにも流用。縮尺により気泡の見かけの大きさが変わる。富山の地形にも共用されるため雪の暗さを確認。
- stone は3m。MATS.stone に applyPBR を使用し、既存の stoneTexture() が後から上書きしないようにする。
- snowwall は8m。wallAlong のUVは既に8で割られているため repeat は1。横が道、縦が高さ。高さ8m超では薄い汚れも周期的に現れる。壁の根元だけをさらに汚す場合は別途高さマスクを使う。
- sanddune は6m。画像の横が風向。走行路では既存の sand 用の法線だけの適用を置換し、色の二重乗算を避ける。周囲の砂地は terrainMaterial のB側に指定。現状の地形は色マップのみを読む。道路と地形のUV方向はカーブでずれるので必要に応じてワールド座標に統一する。

## 検証範囲

measurements.csv は圧縮後の各チャンネル平均、RGB算術平均、ファイルのバイト数。edges.csv は各軸の対向端の平均絶対差と内部の隣接列・行の平均差および99パーセンタイル。端の差が内部の99パーセンタイル以下かを確認。完全な同一画素を要求すると1列重複するため、境界をまたぐ隣接画素として評価。

512px試作後に雪壁の帯、油じみ、石の色差、砂の起伏を緩和。1024pxで再確認後2048pxを出力。昼・夕はJPEGを再読込した斜め平面の簡易GGX照明。色乗算、ゲームの露出、霧、トーンマッピングは含まない。実機の4分割性能は未計測。選択コースの必要な素材だけを読み込むことを推奨。
