import os
import sys

def collect_c_h_files_to_txt(folder_path, output_file="all_c_h_files.txt"):
    """
    收集指定文件夹下所有.c和.h文件的内容，写入到一个txt文件中
    每个文件内容上方会标注 filename：文件名
    """
    # 检查目标文件夹是否存在
    if not os.path.isdir(folder_path):
        print(f"错误：文件夹 '{folder_path}' 不存在！")
        return
    
    # 要查找的文件后缀
    target_extensions = ('.c', '.h')
    
    # 打开输出文件（使用utf-8编码，兼容中文注释）
    with open(output_file, 'w', encoding='utf-8') as out_f:
        file_count = 0  # 统计处理的文件数量
        for root, dirs, files in os.walk(folder_path):
            for file in files:
                if file.lower().endswith(target_extensions):
                    file_count += 1
                    file_path = os.path.join(root, file)
                    try:
                        # 1. 写入分隔线和文件路径（保留原有标识）
                        out_f.write(f"\n{'='*50}\n")
                        out_f.write(f"文件路径：{file_path}\n")
                        out_f.write(f"{'='*50}\n")
                        # 2. 新增 filename 标注（核心修改点）
                        out_f.write(f"filename：{file}\n")
                        out_f.write(f"-"*30 + "\n\n")  # 分隔线区分标注和内容
                        
                        # 3. 写入文件内容
                        with open(file_path, 'r', encoding='utf-8') as in_f:
                            content = in_f.read()
                            out_f.write(content)
                            out_f.write("\n")  # 每个文件内容后加换行
                        
                        print(f"已处理：{file_path}")
                    except UnicodeDecodeError:
                        # 兼容GBK编码文件
                        out_f.write(f"\n{'='*50}\n")
                        out_f.write(f"文件路径：{file_path}\n")
                        out_f.write(f"{'='*50}\n")
                        out_f.write(f"filename：{file}\n")
                        out_f.write(f"-"*30 + "\n\n")
                        
                        with open(file_path, 'r', encoding='gbk') as in_f:
                            content = in_f.read()
                            out_f.write(content)
                            out_f.write("\n")
                        print(f"已处理（GBK编码）：{file_path}")
                    except Exception as e:
                        print(f"处理文件 {file_path} 时出错：{e}")
    
    if file_count == 0:
        print("\n未找到任何.c或.h文件！")
    else:
        print(f"\n✅ 共处理 {file_count} 个文件，汇总到：{os.path.abspath(output_file)}")

if __name__ == "__main__":
    # 自动获取脚本所在的文件夹路径
    target_folder = os.path.abspath(os.path.dirname(__file__))
    
    # 可选：手动指定路径，取消下面注释并修改
    # target_folder = r"C:\your\custom\path"
    
    print(f"开始扫描文件夹：{target_folder}")
    collect_c_h_files_to_txt(target_folder)