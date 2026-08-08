"""
拟合任意闭合图形
需要调整的参数
1.二值化之后的阈值
2.粗识别的大区域面积上下限
3.精识别的小区域宽度，适当调整以适配曲线宽度
4.精识别的色块面积阈值，适当增大以减少识别点数量
4.贪心算法的最长距离限制，避免路径跳跃

"""

import time
import os
import sys
import math


from media.sensor import *
from media.display import *
from media.media import *
from time import ticks_ms
from machine import UART

from machine import FPIOA
from machine import Pin
from machine import UART

# 红色激光点需要确保同时识别到线上和线外
Red_THRESHOLD = [(0, 44, 32, 63, -29, 39),(9, 22, 16, 35, -6, 25), (100, 95, -6, 17, -32, 27), (47, 80, 9, 91, -55, 63), (16, 37, 23, 74, -48, 52)]
BLACK_THRESHOLD = (0, 42, -15, 12, -23, 4)
Binary_Black_threshold = (0, 97)    #用于检测轨迹色块的阈值
cell_size_set = 80                  #色块切割的宽度，需要适配曲线宽度
ExactDetect_pixels_threshold = 500  #精检测的面积阈值
Point_max_distance = 100            #路径点连接的距离上限
large_min_area = 10000              #大色块的最小面积
large_max_area = 100000             #大色块的最大面积

cut_pic_roi = (700, 251, 680, 520)  #图片裁剪尺寸，长宽需为8的倍数

Dead = 10
flag = 0    # 按键状态

Curve_Points = []


sensor = None
corner1, corner2, corner_c = None, None, None

state = 0

def comb(n, k):
    """计算组合数 C(n, k)"""
    if k < 0 or k > n:
        return 0
    if k == 0 or k == n:
        return 1
    k = min(k, n - k)  # 减少计算量
    c = 1
    for i in range(k):
        c = c * (n - i) // (i + 1)
    return c

def hypot(x, y):
    """计算两点之间的欧几里得距离"""
    return (x**2 + y**2) ** 0.5

# 以下函数用于原样本点过少的情况下进行插值并拟合曲线，新方法的样本充足，无需调用

def bezier_curve(points, degree=3, segments=20):
    """
    生成贝塞尔曲线

    参数:
    points: 控制点列表
    degree: 贝塞尔曲线阶数，默认为3（三次贝塞尔）
    segments: 每条曲线段的采样点数
    """
    if len(points) < 2:
        return points

    def bernstein_polynomial(i, n, t):
        """计算伯恩斯坦多项式值"""

        return comb(n, i) * (t ** i) * ((1 - t) ** (n - i))

    curve = []
    # 分段处理控制点，每degree+1个点为一组
    for i in range(0, len(points) - degree, degree):
        control_points = points[i:i+degree+1]
        for t in [j/segments for j in range(segments + 1)]:
            # 计算曲线上的点
            x = sum(bernstein_polynomial(j, degree, t) * control_points[j][0] for j in range(degree+1))
            y = sum(bernstein_polynomial(j, degree, t) * control_points[j][1] for j in range(degree+1))
            x = (int)(x)
            y = (int)(y)
            curve.append((x, y))

    # 处理剩余的点
    if len(points) % degree != 0:
        remaining = len(points) % degree
        if remaining > 1:  # 至少需要两个点才能生成曲线
            # 补全控制点到degree+1个
            control_points = points[-remaining:]
            while len(control_points) < degree + 1:
                control_points.append(control_points[-1])  # 重复最后一个点

            for t in [j/segments for j in range(segments + 1)]:
                x = sum(bernstein_polynomial(j, degree, t) * control_points[j][0] for j in range(degree+1))
                y = sum(bernstein_polynomial(j, degree, t) * control_points[j][1] for j in range(degree+1))
                x = (int)(x)
                y = (int)(y)
                curve.append((x, y))

    return curve

'''
def generate_path(points, segments=20):
    """生成平滑路径点"""
    path = []
    for i in range(len(points)):
        start = points[i]
        end = points[(i+1)%len(points)]
        for j in range(segments):
            ratio = j / segments
            px = start[0] + (end[0]-start[0]) * ratio
            py = start[1] + (end[1]-start[1]) * ratio
            path.append((px, py))
    return path
'''

def detect_and_fit_contour(img, min_area=1000, max_area=100000, cell_size=20, overlap=0.5):
    """检测并拟合任意闭合曲线"""
    # 0. 灰度化提高效率
    img_detect = img.copy()
    img_detect = img_detect.to_grayscale()
#    img.binary([BLACK_THRESHOLD])
#    img_detect.binary([BLACK_THRESHOLD])

    # 1. 粗检测：寻找可能包含目标轮廓的大色块
    large_blobs = img_detect.find_blobs([Binary_Black_threshold],
                                 pixels_threshold=min_area,
                                 area_threshold=min_area,
                                 merge=True)

#    print("debug1\r\n")
    # 过滤面积过大或过小的色块
    valid_blobs = [blob for blob in large_blobs if min_area <= blob.pixels() <= max_area]
    # 存储最终路径点
    path_points = []

    # 2. 对大色块进行区域分割和精检测
    if not len(valid_blobs) == 1:
        print("未找到大色块")
    if len(valid_blobs) == 1:
        for blob in valid_blobs:
            # 获取大色块的边界框
            x, y, w, h = blob.rect()
            # 计算小区域的步长（考虑重叠）
            step = int(cell_size * (1 - overlap))
#            print("debug2\r\n")

            # 3. 区域分割：将大色块划分为多个小区域
            for i in range(0, w, step):
                for j in range(0, h, step):
                    # 定义小区域（确保不超出大色块边界）
                    cell_x = min(x + i, x + w - cell_size)
                    cell_y = min(y + j, y + h - cell_size)
                    cell_w = min(cell_size, x + w - cell_x)
                    cell_h = min(cell_size, y + h - cell_y)
                    # 小区域ROI
                    cell_roi = (cell_x, cell_y, cell_w, cell_h)
#                    print("debug3\r\n")

                    # 4. 精检测：在小区域内寻找色块，每个区域仅找一个
                    cell_blobs = img_detect.find_blobs([Binary_Black_threshold],
                                               pixels_threshold=ExactDetect_pixels_threshold,  # 小区域内阈值可以更低
                                               area_threshold=ExactDetect_pixels_threshold,
                                               roi=cell_roi,
                                               merge=True)
                    # 如果找到色块，添加其中心点到路径
                    if cell_blobs:
                        # 选择最大的色块
                        max_blob = max(cell_blobs, key=lambda b: b.pixels())
                        path_points.append((max_blob.cx(), max_blob.cy()))
                        # 可视化：绘制小区域和检测到的色块
                        img.draw_rectangle(cell_roi, color=(0, 255, 0))
                        img.draw_cross(max_blob.cx(), max_blob.cy(), color=(255, 0, 0))
#                        print("debug4\r\n")
#    print("debug5\r\n")

    # 5. 平滑处理：如果路径点足够多，生成平滑曲线
    if len(path_points) > 3:
        # 按位置排序路径点（使用简单的贪心算法）
        sorted_points = sort_points_sequentially(path_points)
        # 添加首尾相连，形成闭合路径
        if sorted_points:
            sorted_points.append(sorted_points[0])
#            print("debug6\r\n")
            # 绘制平滑路径
            for i in range(len(sorted_points) - 1):
#                print("debug7\r\n")
#                print(sorted_points[i])
                img.draw_line(sorted_points[i][0],sorted_points[i][1],sorted_points[i+1][0],sorted_points[i+1][1], color=(0, 0, 255), thickness=2)
                print("11111111111\r\n")
        print(sorted_points)
        sorted_points = bezier_curve(sorted_points, segments = 10)
        print(sorted_points)

        return sorted_points
    return path_points

def sort_points_sequentially(points, max_distance=200):
    """将点按顺序排列形成连续路径（带最长距离限制）"""
    n = len(points)
    if n == 0:
        return []

    # 预计算距离矩阵（避免重复计算）
    dist_matrix = [[0.0] * n for _ in range(n)]
    for i in range(n):
        x1, y1 = points[i]
        for j in range(i + 1, n):
            x2, y2 = points[j]
            dx = x2 - x1
            dy = y2 - y1
            dist = (dx ** 2 + dy ** 2) ** 0.5
            dist_matrix[i][j] = dist
            dist_matrix[j][i] = dist

    # 初始化路径
    path = [0]  # 从第一个点开始
    unvisited = list(range(1, n))

    while unvisited:
        current = path[-1]
        min_dist = float('inf')
        next_point = None

        # 找到最近的有效点
        for i in unvisited:
            dist = dist_matrix[current][i]
            if (max_distance is None or dist <= max_distance) and dist < min_dist:
                min_dist = dist
                next_point = i

        # 如果没有找到有效点，退出
        if next_point is None:
            break

        # 更新路径
        path.append(next_point)
        unvisited.remove(next_point)

    # 转换为原始点列表
    return [points[i] for i in path]

# 画出轨迹
def Draw_Curve(List):
    if(List):
        for i in range(len(List)-1):
            img.draw_cross(List[i][0], List[i][1], color=(255, 0, 0))
            img.draw_line(List[i][0],List[i][1],List[i+1][0],List[i+1][1], color=(0, 0, 255), thickness=2)
        img.draw_cross(List[0][0], List[0][1], color=(0, 255, 0))   #另外标出第一个点







# 计算两点之间相对距离
def Error_Calculate(cur_x, cur_y, target_x, target_y):
    return target_x-cur_x, target_y-cur_y

# 计算闭合路径点(首尾相连)各点的相对距离
def List_Error_Calculate(List):
    List_Error = []
    for i in range(len(List)-1):
        List_Error.append((List[i+1][0] - List[i][0], List[i+1][1] - List[i][1]))
    return List_Error
# 寻找激光点
def Find_Light():
    blobs = img.find_blobs(Red_THRESHOLD, False,\
                           (0, 0, 640, 640), x_stride=1, y_stride=1, \
                           pixels_threshold=30, margin=False)
    for blob in blobs:
        img.draw_rectangle(blob.x(), blob.y(), blob.w(), blob.h(), color=(0, 255, 0), thickness=2, fill=False)
        light_x = blob.x() + blob.w() / 2
        light_y = blob.y() + blob.h() / 2
    if(len(blobs)):
        return light_x, light_y
#    print(blobs)
#    if len(blobs)==1:
#        return light_x, light_y
#    else:
#        return None

# 死区判断
def Dead_Detect(error_x, error_y):
    if(-Dead < error_x < Dead and -Dead < error_y < Dead):
        return 1
    else:
        return 0



# 控制激光点依次经过路径点
#def Control_Light_Through_Curve(List):
#    light_x, light_y = 0, 0
#    error_x, error_y = 0, 0
#    light_pos = None
#    if(len(List) == 0):
#        send_data = "@x_error:{}%".format(error_x) + "y_error:{}%\r\n".format(error_y)
#        uart2.write(send_data)
#        uart2.write("\r\n")
#        return List            # 如果为空直接返回
#    else:
#        point = List[0]
#        light_pos = Find_Light()  # 寻找激光点
#        if light_pos is None:
#            print("未检测到有效激光点，跳过本次控制")
#            return List

#        light_x, light_y = light_pos
#        error_x, error_y = Error_Calculate(light_x, light_y, point[0], point[1])    #计算激光点与目标点相对误差
#        while(Dead_Detect(error_x, error_y) == 1):  #移除死区所有路径点
#            if not List:
##                List.remove(point)
#                List.pop(0)
#                point = List[0]
#                error_x, error_y = Error_Calculate(light_x, light_y, point[0], point[1])    #计算激光点与目标点相对误差

#        # 将非死区目标点误差信息传给主控，控制激光点移动至目标点
#        error_x = (int)(error_x)
#        error_y = (int)(error_y)
#        send_data = "@x_error:{}%".format(error_x) + "y_error:{}%\r\n".format(error_y)
#        uart2.write(send_data)
#        uart2.write("\r\n")
#        print(send_data)
#        return List

def Control_Light_Through_Curve(path_points):
    # 初始化激光位置和误差
    light_x, light_y = 0, 0
    error_x, error_y = 0, 0

    # 如果路径点列表为空，直接发送零误差并返回
    if not path_points:
        error_x = 0
        error_y = 0
        send_data = f"@x_error:{error_x}%y_error:{error_y}%\r\n"
        uart2.write(send_data)
        return path_points

    # 寻找激光点位置
    light_pos = Find_Light()
    if light_pos is None:
        print("未检测到有效激光点，跳过本次控制")
        return path_points

    light_x, light_y = light_pos

    # 处理死区点 - 移除所有连续的死区点
    while path_points:
        current_point = path_points[0]
        error_x, error_y = Error_Calculate(light_x, light_y, current_point[0], current_point[1])

        if Dead_Detect(error_x, error_y):
            path_points.pop(0)  # 移除当前死区点
        else:
            break  # 找到非死区点后退出循环

    # 如果处理后列表为空，发送零误差
    if not path_points:
        error_x = 0
        error_y = 0

    # 发送误差数据到主控
    send_data = f"@x_error:{int(error_x)}%y_error:{int(error_y)}%\r\n"
    uart2.write(send_data)
    print(send_data)

    return path_points



try:
    print("camera_test")

    sensor = Sensor(width=1920, height=1080)
    sensor.reset()

    # 鼠标悬停在函数上可以查看允许接收的参数
    sensor.set_framesize(width=1920, height=1080)
    sensor.set_pixformat(Sensor.RGB565)

    Display.init(Display.LT9611, to_ide=True)
    # 初始化媒体管理器
    MediaManager.init()
    # 启动 sensor
    sensor.run()

    fpioa = FPIOA()
#    fpioa.help()
    # 按键与串口
    fpioa.set_function(53, FPIOA.GPIO53)
    fpioa.set_function(11, FPIOA.UART2_TXD)
    fpioa.set_function(12, FPIOA.UART2_RXD)
    key = Pin(53, Pin.IN, Pin.PULL_DOWN)
    uart2 = UART(UART.UART2, 115200)

    # 激光头，左信号，中5v，右GND
    fpioa.set_function(33, FPIOA.GPIO33)
    pin = Pin(33, Pin.OUT)
    pin.value(0)


    clock = time.clock()

    while True:
        # 检测按键
        if key.value() == 1:
            flag = (flag + 1) % 2
            time.sleep_ms(100)
        # 检测串口控制信息
        if uart2.read() == b"#snap$":
            flag = (flag + 1) % 2
            time.sleep_ms(100)

        pin.value(1)
        clock.tick()
        os.exitpoint()
        img = sensor.snapshot(chn=CAM_CHN_ID_0)
        img = img.copy(roi=cut_pic_roi)    #裁剪图片，宽高必须为8的倍数


        # 如果按键按下，捕获当前曲线轨迹
        if flag==1:
            Curve_Points = detect_and_fit_contour(img, min_area=large_min_area, max_area=large_max_area, cell_size=cell_size_set, overlap=0.5)
            flag = 0
        # 否则画出轨迹
        else:
#            print(Curve_Points)
            Draw_Curve(Curve_Points)

#        detect_and_fit_contour(img, min_area=large_min_area, max_area=large_max_area, cell_size=cell_size_set, overlap=0.5)
        Curve_Points = Control_Light_Through_Curve(Curve_Points)

        time.sleep_ms(1)
        img.compressed_for_ide()
        Display.show_image(img)

except KeyboardInterrupt as e:
    print("用户停止: ", e)
except BaseException as e:
    print(f"异常: {e}")
finally:
    if isinstance(sensor, Sensor):
        sensor.stop()
    Display.deinit()
    os.exitpoint(os.EXITPOINT_ENABLE_SLEEP)
    time.sleep_ms(100)
    MediaManager.deinit()
