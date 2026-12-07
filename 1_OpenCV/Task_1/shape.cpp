#include <opencv2/opencv.hpp>
#include <iostream>
#include <algorithm>

int main(){
    cv::Mat src=cv::imread("./input/shapes.png",cv::IMREAD_COLOR);
    if(src.empty()){
        std::cout<<"读取失败"<<std::endl;
        return -1;
    }
    cv::Mat whiteMask;
    cv::inRange(src,cv::Scalar(245,245,245),cv::Scalar(255,255,255),whiteMask);

    cv::Mat mask;
    cv::bitwise_not(whiteMask,mask);

    std::vector<std::vector<cv::Point>> contours;

    cv::findContours(mask,contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);

    for(size_t i=0;i<contours.size();i++){
        double area=cv::contourArea(contours[i]);
        if(area<50) continue;
        std::cout<<"轮廓"<<i<<",面积=："<<area<<",外接矩形="<<cv::boundingRect(contours[i])<<std::endl;
    }


    const cv::String windowName="Contour Area Filter";
    cv::namedWindow(windowName,cv::WINDOW_NORMAL);

    int minAreaSlider=0,maxAreaSlider=100000;

    const int areaLimit=100000;

    cv::createTrackbar(
        "Min Area",
        windowName,
        &minAreaSlider,
        areaLimit,
        nullptr
    );

    cv::createTrackbar(
        "Max Area",
        windowName,
        &maxAreaSlider,
        areaLimit,
        nullptr
    );
    cv::Mat canvas;
    while(true){
        canvas=src.clone();
        int low = cv::getTrackbarPos("Min Area", windowName);
        int high = cv::getTrackbarPos("Max Area", windowName);

        if(low>high){
            std::swap(low,high);
        }

        for(size_t i=0;i<contours.size();i++){
            double area=cv::contourArea(contours[i]);
            if(area<50||area<low||area>high){
                continue;
            }

            cv::drawContours(canvas,contours,static_cast<int> (i), cv::Scalar(0,0,255),2);

            cv::Rect box=cv::boundingRect(contours[i]);

            cv::Point textPosition(
                box.x,std::max(20,box.y-8)
            );

            cv::putText(canvas, cv::format("%.0f",area),textPosition,cv::FONT_HERSHEY_SIMPLEX,0.6, cv::Scalar(0,0,255),2);



        }
        cv::imshow(windowName,canvas);

        int key=cv::waitKey(30);

        if((key&0xFF)=='q'){
            break;
        }
    }
    cv::imwrite("output/part2_contour_area.png",canvas);

    cv::destroyWindow(windowName);

    return 0;
}
