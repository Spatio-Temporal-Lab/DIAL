# Crush Ablation

##### francoisesagan

## 四种消融算法

### 1. `crush_best_alpha`

- 编码：`crush_best_alpha_encode()` 启用配置 `exhaustive_alpha_search`。
- 在 `uniAlpha()` 中遍历当前批次出现的所有 alpha，利用 `simulate_forced_alpha()` 对每个候选 alpha 重新压缩并比较比特开销，获得最优选择后调用 `finalizeSelection()` 固定该 alpha
- 解码：`crush_best_alpha_decode()` 默认

### 2. `crush_wo_uni-alpha`

- 编码：`crush_wo_uni_alpha_encode()` 使用5位保存alpha，对每个数据单独计算base
- 解码：`crush_wo_uni_alpha_decode()` 根据保存的alpha计算base并进行还原

### 3. `crush_wo_offset`

- 编码：`crush_wo_offset_encode()` 关闭 `use_offset`。`offset_v2()` 检测到配置后立即返回，将 offset 置零并跳过后续偏移与补偿逻辑
- 解码：`crush_wo_offset_decode()` 在解析 offset 标志时发现编码阶段未写入 offset，复原时不做额外加减操作

### 4. `crush_wo_rle`

- 编码：`crush_wo_rle_encode()` 关闭 `use_rle`。`serializeAdaRLE()` 在非 RLE 模式下按位输出 sign / exception 序列，不再写入 RLE 元信息
- 解码：`crush_wo_rle_decode()` 对应地逐位读取标志位，绕过 RLE 的解码流程，保证数据对齐
