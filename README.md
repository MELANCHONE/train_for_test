# 题库训练器

基于 Qt 6 Widgets 的选择题训练器，支持单选题、多选题、判断题和简答题。

## 功能

- 导入 `.xlsx` / `.xlsm` 题库
- 单选、多选、判断、简答四种题型
- 训练题目随机抽取且不重复
- 根据题库数量限制训练题数
- 题库导入、重命名和删除
- 提交答案后显示正确答案和解析
- 错误答案显示红色，正确选项显示绿色
- 完成训练后在独立总结页显示错题列表，内容超出窗口时可用滚轮、滚动条或键盘浏览
- 错题同时显示已选答案、选错项、漏选项、正确选项全文和解析，选错为红色、正确为绿色
- 简答题默认隐藏答案，可显示/隐藏答案并点击“看完了，下一题”

## Excel 格式

Excel 至少需要包含：

- `题目`
- `答案`

单选题和多选题还需要选项列，可以使用 `A`、`B`、`C`、`D`、`E`，也可以使用 `选项A`、`选项B` 等表头。判断题可以只填写题目和答案，答案支持“正确/错误”或 `A/B`。

简答题只需填写“题目”和“答案”两列，也可以增加“解析”列。简答题训练默认隐藏答案，点击“显示答案”查看，点击“看完了，下一题”进入下一题。

## 开发环境

- Qt 6.11.0 MinGW 64-bit
- CMake
- MinGW 13.1.0
- Windows 64 位

## 构建

在 Qt Creator 中打开项目，选择 Qt 6 MinGW 64-bit Kit，配置为 Release 后构建。

也可以在 Qt MinGW 环境中执行：

```powershell
cmake -S . -B build/release -G "MinGW Makefiles" `
  -DCMAKE_PREFIX_PATH=H:/qt/6.11.0/mingw_64 `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=H:/qt/Tools/mingw1310_64/bin/gcc.exe `
  -DCMAKE_CXX_COMPILER=H:/qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build/release --parallel 1
```

## 打包绿色版

推荐在项目根目录运行 `powershell -ExecutionPolicy Bypass -File tools/package_release.ps1`。
脚本会编译 Release、收集 Qt 和 MinGW 运行依赖，并输出 `dist/题库训练器-绿色版.zip`。
发布包包含非嵌入式科目的示例题库；在对应题型入口导入即可使用。填空题可使用简答题入口自查答案。

```powershell
New-Item -ItemType Directory -Force dist/题库训练器
Copy-Item build/release/train_for_test.exe dist/题库训练器/ -Force
& H:/qt/6.11.0/mingw_64/bin/windeployqt.exe `
  --release --compiler-runtime --no-translations `
  dist/题库训练器/train_for_test.exe
Compress-Archive -Path dist/题库训练器 `
  -DestinationPath dist/题库训练器-绿色版.zip -Force
```

发布时需要上传整个 `题库训练器-绿色版.zip`，不能只上传 exe。

## 错题总结回归检查

```powershell
cmake -S . -B build/release -DTRAINER_BUILD_TESTS=ON
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure
```

运行测试时请确保 Qt 和 MinGW 的 bin 目录位于当前进程的 PATH 中。

