#include <opencv2/opencv.hpp>
#include <iostream>

int main(){
    cv::Mat coin = cv::imread("./input/coins.png",cv::IMREAD_GRAYSCALE | cv::IMREAD_ANYDEPTH);
    if (coin.empty()){
        std::cout << "请确认图像文件名称是否正确" << std::endl;
        return -1;
    }
    cv::Mat out;
        cv::adaptiveThreshold(
            coin, out,
            255,
            cv::ADAPTIVE_THRESH_GAUSSIAN_C,  //邻域权重：高斯加权平均
            cv::THRESH_BINARY,
            11,
            2
        );
    cv::imwrite("out.png", out);
    cv::Mat eroded,dilate,inverted,closed;
    cv::Mat k3 = cv::Mat::ones(3, 3, CV_8U);
    cv::dilate(out,dilate,k3);
    cv::erode(dilate,eroded,k3);
    cv::imwrite("eroded.png", eroded);

    cv::Mat blurred;
    cv::GaussianBlur(coin, blurred, cv::Size(5, 5), 1.2);

    std::vector<cv::Vec3f> circles;

    cv::HoughCircles(
        blurred,
        circles,
        cv::HOUGH_GRADIENT,
        1,
        55,
        100,
        40,
        30,
        65
    );

    std::cout << "检测到硬币数量：" << circles.size() << std::endl;
    cv::Mat result;
    cv::cvtColor(coin, result, cv::COLOR_GRAY2BGR);

    for (const cv::Vec3f& c : circles) {
        cv::Point center(cvRound(c[0]), cvRound(c[1]));
        int radius = cvRound(c[2]);

        // 硬币圆周
        cv::circle(result, center, radius,
                   cv::Scalar(255, 0, 255), 2);

        // 圆心
        cv::circle(result, center, 2,
                   cv::Scalar(0, 255, 0), cv::FILLED);
    }

    cv::imwrite("output/part1_coins_result.png", result);

    cv::Mat src = cv::imread("./input/coins.png", cv::IMREAD_COLOR);

    if (src.empty()) {
        std::cout << "彩色原图读取失败" << std::endl;
        return -1;
    }

    int index = 1;

    for (const cv::Vec3f& c : circles) {// 开始遍历霍夫圆
        int x = cvRound(c[0]);
        int y = cvRound(c[1]);
        int r = cvRound(c[2]);

        cv::Rect roi(
            x - r,// 左上角 x
            y - r,// 左上角 y
            2 * r,// 宽度
            2 * r // 高度
        );

        // 防止靠近图像边缘的圆造成 ROI 越界
        cv::Rect imageBounds(0, 0, src.cols, src.rows);
        cv::Rect safeRoi = roi & imageBounds;

        if (safeRoi.empty()) {
            continue;
        }

        cv::Mat coinImage = src(safeRoi).clone();

        cv::String filename = cv::format(
            "output/part1_coin_%02d.png", index++
        );

        cv::imwrite(filename, coinImage);
    }

    return 0;
}
