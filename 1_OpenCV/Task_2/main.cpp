#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <limits>
#include <algorithm>

cv::Mat correction(std::vector<std::vector<cv::Point>> contours,cv::Mat image){
    std::vector<cv::Point> bestQuad;
    double bestArea=0.0;

    for(const std::vector<cv::Point>& contour:contours){
        double area=cv::contourArea(contour);

        if(area<image.total()*0.001){
            continue;
        }

        double perimeter=cv::arcLength(contour,true);

        std::vector<cv::Point> quad;

        cv::approxPolyDP(contour,quad,0.02*perimeter,true);

        std::cout<<"面积："<<area<<",拟合定点数="<<quad.size()<<std::endl;

        if(quad.size()!=4){
            continue;
        }
        if (!cv::isContourConvex(quad)) {//凸性检查
                continue;
        }

        cv::RotatedRect box = cv::minAreaRect(quad);

        float longSide = std::max(
            box.size.width,
            box.size.height
        );

        float shortSide = std::min(
            box.size.width,
            box.size.height
        );
        if (shortSide < 1.0f) {
            continue;
        }

        float aspectRatio = longSide / shortSide;
        if (aspectRatio < 1.2f || aspectRatio > 3.0f) {
            continue;
        }
        double quadArea = cv::contourArea(quad);

        if (quadArea > bestArea) {
            bestArea = quadArea;
            bestQuad = quad;
        }


    }
    if (bestQuad.empty()) {
        return cv::Mat();
    }

    std::vector<cv::Point2f> srcQuad(4);

    float minSum = std::numeric_limits<float>::max();
    float maxSum = std::numeric_limits<float>::lowest();
    float minDiff = std::numeric_limits<float>::max();
    float maxDiff = std::numeric_limits<float>::lowest();

    for (const cv::Point& p : bestQuad) {
        cv::Point2f pf = p;

        float sum = p.x + p.y;
        float diff = p.x - p.y;

        if (sum < minSum) {
            minSum = sum;
            srcQuad[0] = pf; // 左上角
        }

        if (diff > maxDiff) {
            maxDiff = diff;
            srcQuad[1] = pf; // 右上角
        }

        if (sum > maxSum) {
            maxSum = sum;
            srcQuad[2] = pf; // 右下角
        }

        if (diff < minDiff) {
            minDiff = diff;
            srcQuad[3] = pf; // 左下角
        }

    }
    double topWidth = cv::norm(srcQuad[1] - srcQuad[0]);
    double bottomWidth = cv::norm(srcQuad[2] - srcQuad[3]);
    double rightHeight = cv::norm(srcQuad[2] - srcQuad[1]);
    double leftHeight = cv::norm(srcQuad[3] - srcQuad[0]);

    int width = cvRound(std::max(topWidth, bottomWidth));
    int height = cvRound(std::max(rightHeight, leftHeight));

    std::vector<cv::Point2f> dstQuad = {
        cv::Point2f(0.0f, 0.0f),                       // 左上角
        cv::Point2f(width - 1.0f, 0.0f),               // 右上角
        cv::Point2f(width - 1.0f, height - 1.0f),      // 右下角
        cv::Point2f(0.0f, height - 1.0f)               // 左下角
    };

    cv::Mat transform = cv::getPerspectiveTransform(
        srcQuad,
        dstQuad
    );
    cv::Mat result;
    cv::warpPerspective(
        image,                 // 使用没有画线的原图
        result,
        transform,
        cv::Size(width, height)
    );
    return result;
}

void sign_detection(const cv::Mat& image, int index){

    cv::Mat hsv;
    cv::cvtColor(image,hsv,cv::COLOR_BGR2HSV);

    cv::Mat blueMask,greenMask;

    cv::inRange(hsv,cv::Scalar(90,80,50),cv::Scalar(130,255,255),blueMask);
    cv::inRange(
        hsv,
        cv::Scalar(78, 100, 100),
        cv::Scalar(88, 255, 255),
        greenMask
    );


    cv::Mat k5 = cv::Mat::ones(5, 5, CV_8U);
    cv::Mat blueMask_,greenMask_;

    cv::Mat temp;
    cv::dilate(blueMask,temp,k5);
    cv::erode(temp,blueMask_,k5);

    cv::dilate(greenMask,temp,k5);
    cv::erode(temp,greenMask_,k5);

    std::vector<std::vector<cv::Point>> blueContours,greenContours;
    cv::findContours(blueMask_,blueContours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
    cv::findContours(greenMask_,greenContours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);

    cv::Mat blueResult=correction(blueContours,image);
    cv::Mat greenResult=correction(greenContours,image);

    if (!blueResult.empty()) {
        cv::String outputPath = cv::format(
            "blue/part1_blue_%d.png",
            index
        );
     if (!cv::imwrite(outputPath, blueResult)) {
            std::cerr << "蓝色结果保存失败：" << outputPath << std::endl;
        }
    } else {
        std::cerr << "第 " << index << " 张图没有找到蓝色指示牌\n";
    }

    if (!greenResult.empty()) {
        cv::String outputPath = cv::format(
            "green/part1_green_%d.png",
            index
        );

        if (!cv::imwrite(outputPath, greenResult)) {
            std::cerr << "绿色结果保存失败：" << outputPath << std::endl;
        }
    } else {
        std::cerr << "第 " << index << " 张图没有找到绿色指示牌\n";
    }

}

int main(){
    for (int i = 1; i <= 3; ++i) {
        cv::String inputPath = cv::format("./images/test%d.png",i);
        cv::Mat image = cv::imread(inputPath);
        if (image.empty()) {
           std::cerr<<"读取失败："<< inputPath << std::endl;
           continue;
        }
        std::cout <<"\n正在处理："<< inputPath << std::endl;

        sign_detection(image, i);
    }
    return 0;
}
