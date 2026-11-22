# MMS 坐标输入方式验证记录

日期：2026-11-20。用户确认老师使用的就是本机 `mms-main/bin/mms.app`。

## 结论与证据链

这版 MMS 的 Mouse Algorithm 对话框只有 Name、Directory、Build Command 和 Run Command，没有单独的包裹编辑框，也没有 `getPackages` 协议命令。包裹坐标需要填在 **Run Command** 中，作为进程参数进入 C 的 `argv`。不能把坐标直接塞进 stdin：stdin 正用于读取传感器回复和动作 ack。

本机模拟器源码可核对：`src/ConfigDialog.cpp` 创建上述四项；`src/ProcessUtilities.cpp` 的 `QProcess::splitCommand` 拆分 Run Command，再用 `QProcess::start(bin,args)` 启动程序；仓库 `API.h/.c` 也没有读取包裹列表的接口。模拟器源码没有被修改。

真实 GUI 最小探针：

```text
./build-member1/micromouse --check-input 15 15 0 0 4 2 0 1
```

MMS 的 Run Output 实际收到：

```text
Input source=arguments packages=4 max_moves=18446744073709551615
Package[0]=(15,15)
Package[1]=(0,0)
Package[2]=(4,2)
Package[3]=(0,1)
```

数值 `18446744073709551615` 是本机 `SIZE_MAX`，表示没有设置移动上限。`--check-input` 只核对输入，退出码 0、没有发出任何 MMS 协议命令；GUI 的 COMPLETE 在这里表示探针成功退出，不表示完成了配送。

![MMS Run Command 设置](evidence/input-config.png)
![MMS 实际读取结果](evidence/input-result.png)

## 正常运行方式：保留原格式

```text
./build-member1/micromouse 1 0 0 1
./build-member1/micromouse --max-moves 200 1 0 0 1
```

每两个数是一个 `(x,y)`。上例先收 `(1,0)`，再收 `(0,1)`。数组下标从 0 开始，但下标不是坐标。顺序不排序、不去重；重复坐标仍保留，由既有 Mission 按序处理。

## 可选文件适配

```text
./build-member1/micromouse --packages-file examples/member1/branching-6.txt
./build-member1/micromouse --check-input --packages-file examples/member1/branching-6.txt
```

文件每行 `x y`，可有空行和 `#` 注释，接受 LF/CRLF；路径相对 MMS Directory 解析，有空格的路径需双引号。坐标限定 0..15，最多 256 个；多余列、缺坐标、负值、超长行、NUL 字节、文件错误或过多包裹全部在移动前拒绝。文件输入和直接坐标不能混用。所有选项必须放在坐标之前。

文件是可选的最小适配，并不意味着 MMS 会自动生成它。老师只需改 Run Command 的数字，或者由老师/组员维护明确指定的文件；程序不猜测未知环境变量，不占用 stdin，不假设存在特殊包裹 API。

## 与 Member 2 的调用约定

`PackageInput input` 保存读取结果。成功返回后：

```c
mission_init(&mission, input.packages, input.package_count, input.max_moves);
```

`Position` 是两个整数 `x,y`；`package_count` 是有效元素数量。读取函数成功后才整体写回结果；读取失败时 main 返回 2，尚未启动传感器/移动。`check_only` 供输入探针使用。正常输入和诊断只写 stderr，stdout 专用于 MMS。
