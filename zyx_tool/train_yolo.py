import os
os.environ['KMP_DUPLICATE_LIB_OK'] = 'True'
import argparse
import sys
import yaml
import tempfile
from ultralytics import YOLO

def main():
    sys.stdout.reconfigure(line_buffering=True)
    sys.stderr.reconfigure(line_buffering=True)

    parser = argparse.ArgumentParser(description="YOLO Training")
    parser.add_argument('--train', type=str, required=True, help='训练集图片路径')
    parser.add_argument('--val', type=str, required=True, help='验证集图片路径')
    parser.add_argument('--epochs', type=int, default=150)
    parser.add_argument('--batch', type=int, default=16)
    parser.add_argument('--imgsz', type=int, default=640)
    parser.add_argument('--lr', type=float, default=0.01)
    args = parser.parse_args()

    print(f"🚀 准备加载 YOLOv8n 模型...")
    print(f"📂 训练集: {args.train}")
    print(f"📂 验证集: {args.val}")
    print(f"⚙️ 参数: Epochs={args.epochs}, Batch={args.batch}, Imgsz={args.imgsz}, LR={args.lr}")
    print("-" * 30)

    # 自动检测类别
    classes = detect_classes(args.train)
    if not classes:
        # 默认类别
        classes = ['red', 'yellow', 'green', 'off', 'wait_on']
    print(f"📋 检测到 {len(classes)} 个类别: {classes}")

    # 动态生成 data.yaml
    data_config = {
        'path': os.path.dirname(args.train),
        'train': args.train,
        'val': args.val,
        'nc': len(classes),
        'names': classes
    }
    # 保存到临时文件
    with tempfile.NamedTemporaryFile(mode='w', suffix='.yaml', delete=False, encoding='utf-8') as f:
        yaml.dump(data_config, f, default_flow_style=False, allow_unicode=True)
        data_yaml_path = f.name
    print(f"📁 生成配置文件: {data_yaml_path}")
    try:
        model = YOLO('yolov8n.pt')
        model.train(
            data=data_yaml_path,
            epochs=args.epochs,
            batch=args.batch,
            imgsz=args.imgsz,
            lr0=args.lr,
            project='C:/Users/96089/PycharmProjects/zyx_results',
            name='yolo_traffic_lights',
            verbose=True,
            plots=True
        )
        print("\n✅ 训练成功结束！")
    except Exception as e:
        print(f"\n❌ 训练发生错误: {str(e)}", file=sys.stderr)
        sys.exit(1)
    finally:
        # 清理临时文件
        if os.path.exists(data_yaml_path):
            os.unlink(data_yaml_path)
            print(f"🧹 已清理临时配置文件: {data_yaml_path}")

def detect_classes(train_path):
    """从训练集标注文件中自动检测类别"""
    classes = set()

    # 查找标注目录
    label_dir = train_path.replace('/images/', '/labels/')
    if not os.path.exists(label_dir):
        label_dir = train_path.replace('\\images\\', '\\labels\\')
    if not os.path.exists(label_dir):
        print(f"⚠️ 标注目录不存在: {label_dir}，使用默认类别")
        return []

    # 读取所有标注文件
    label_files = [f for f in os.listdir(label_dir) if f.endswith('.txt')]
    if not label_files:
        print(f"⚠️ 标注目录为空: {label_dir}，使用默认类别")
        return []
    print(f"📄 正在扫描 {len(label_files)} 个标注文件...")

    # 读取所有文件，确保检测到全部类别
    for label_file in label_files:
        file_path = os.path.join(label_dir, label_file)
        try:
            with open(file_path, 'r') as f:
                for line in f:
                    parts = line.strip().split()
                    if parts:
                        class_id = int(parts[0])
                        classes.add(class_id)
        except:
            continue

    # 如果没有找到类别，使用默认
    if not classes:
        print(f"⚠️ 未检测到任何类别，使用默认类别")
        return []

    # 将类别ID映射到名称
    class_names = {
        0: 'red',
        1: 'yellow',
        2: 'green',
        3: 'off',
        4: 'wait_on'
    }

    result = []
    for i in sorted(classes):
        if i in class_names:
            result.append(class_names[i])
        else:
            result.append(f'class_{i}')

    return result

if __name__ == '__main__':
    main()