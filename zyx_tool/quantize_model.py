# 对训练好的模型做量化  C++ 的"量化"按钮

import argparse
import torch
import os
from ultralytics import YOLO

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--weights', type=str, required=True, help='输入模型路径 (.pt)')
    parser.add_argument('--format', type=str, default='torchscript', help='导出格式')
    parser.add_argument('--int8', type=bool, default=True, help='是否INT8量化')
    args = parser.parse_args()

    # 检查输入文件是否存在
    if not os.path.exists(args.weights):
        print(f"❌ 错误：找不到模型文件 {args.weights}")
        return

    print(f"📦 正在加载模型: {args.weights}")

    try:
        model = YOLO(args.weights)
        print(f"📦 正在准备 {args.format} 格式的模型...")

        if args.format == 'torchscript':
            print("⚙️ 检测到 TorchScript 请求，触发 PyTorch 原生 PTQ 动态量化...")

            # 1. 核心：手动调用 PyTorch 动态量化 API
            # 将底层模型中的 Linear 层动态压缩为 8 位整型 (qint8)
            model.model = torch.quantization.quantize_dynamic(
                model.model,
                {torch.nn.Linear},      # 只量化全连接层
                dtype=torch.qint8        # 8位整型
            )
            print("✅ 动态权重压缩完成 (FP32 → INT8)")

            # 2. 导出 TorchScript
            # 确定输出路径
            weights_dir = os.path.dirname(args.weights)
            output_path = os.path.join(weights_dir, "best.torchscript")

            print(f"📤 正在导出 TorchScript 到: {output_path}")
            model.export(
                format=args.format,
                imgsz=1280,
                # 不传递 int8 参数，因为已经手动量化
            )
            print(f"✅ 导出完成: {output_path}")

        else:
            # 其他格式 (ONNX, TensorRT 等) 走官方流程
            print(f"⚙️ 使用 Ultralytics 默认导出流程 (format={args.format})")
            model.export(
                format=args.format,
                int8=args.int8,
                imgsz=1280
            )

        print("✅ 量化任务成功结束！")

    except Exception as e:
        print(f"❌ 量化过程中发生错误: {str(e)}")
        raise

if __name__ == "__main__":
    main()