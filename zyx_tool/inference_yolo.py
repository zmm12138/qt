import sys
import json
import os
import shutil
import time
from datetime import datetime
from ultralytics import YOLO

def main():
    # 保存备份数据集
    dataset_base = "C:/Users/96089/PycharmProjects/zyx_tool_datasets/inference_dataset"
    save_img_dir = os.path.join(dataset_base, "images")
    save_txt_dir = os.path.join(dataset_base, "labels")

    os.makedirs(save_img_dir, exist_ok=True)
    os.makedirs(save_txt_dir, exist_ok=True)

    # 接收 Qt 传来的参数（模型路径、图片路径、置信度）
    model_path = sys.argv[1]
    image_path = sys.argv[2]
    conf_val = float(sys.argv[3])

    try:
        model = YOLO(model_path, task='detect')

        # 使用时间戳创建唯一目录，避免覆盖
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")[:-3]
        unique_name = f"inference_{timestamp}"
        results = model.predict(source=image_path, conf=conf_val, imgsz=1280, save=True,
                                project='C:/Users/96089/PycharmProjects/zyx_results/inference_temp',
                                name=unique_name, exist_ok=True, verbose=False)

        img_name = os.path.basename(image_path)
        base_name = os.path.splitext(img_name)[0]

        shutil.copy(image_path, os.path.join(save_img_dir, img_name))

        stats = {"red": 0, "yellow": 0, "green": 0, "off": 0, "wait_on": 0}
        label_lines = []

        for result in results:
            for box in result.boxes:
                cls_id = int(box.cls)
                cls_name = model.names[cls_id]
                stats[cls_name] = stats.get(cls_name, 0) + 1
                # 统计数量
                xywhn = box.xywhn.cpu().numpy()[0]
                # 生成txt标注行
                label_lines.append(f"{cls_id} {xywhn[0]} {xywhn[1]} {xywhn[2]} {xywhn[3]}")

        with open(os.path.join(save_txt_dir, f"{base_name}.txt"), 'w') as f:
            f.write("\n".join(label_lines))

        # 获取实际保存的文件名
        save_dir = results[0].save_dir
        saved_files = [f for f in os.listdir(save_dir)
                       if f.lower().endswith(('.jpg', '.jpeg', '.png'))
                       and not f.startswith('.')]
        if saved_files:
            actual_filename = saved_files[0]
            show_path = os.path.abspath(os.path.join(save_dir, actual_filename)).replace('\\', '/')
        else:
            show_path = image_path.replace('\\', '/')

        # 把结果打包成字典output，转化为JSON字符串打印给C++
        output = {
            "stats": stats,
            "save_path": show_path,
            "dataset_path": save_img_dir.replace('\\', '/')
        }
        print(json.dumps(output))
        sys.stdout.flush()

    except Exception as e:
        print(json.dumps({"error": str(e)}))

if __name__ == "__main__":
    main()