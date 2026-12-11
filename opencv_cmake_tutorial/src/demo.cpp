#include <opencv2/opencv.hpp>
#include <iostream>

// 最小可运行示例：读图 -> 灰度 -> Canny -> 存图
// 用法: ./demo [图片路径]  不传路径则生成一张测试图
int main(int argc, char** argv) {
    std::cout << "OpenCV 版本: " << CV_VERSION << std::endl;

    cv::Mat img;
    if (argc > 1) {
        img = cv::imread(argv[1], cv::IMREAD_COLOR);
        if (img.empty()) {
            std::cerr << "读取失败: " << argv[1] << std::endl;
            return -1;
        }
    } else {
        img = cv::Mat(480, 640, CV_8UC3, cv::Scalar(40, 40, 40));
        cv::circle(img, cv::Point(240, 180), 90, cv::Scalar(0, 200, 255), -1);
        cv::rectangle(img, cv::Point(380, 260), cv::Point(580, 420), cv::Scalar(80, 220, 120), -1);
        cv::putText(img, "OpenCV " CV_VERSION, cv::Point(30, 440),
                    cv::FONT_HERSHEY_SIMPLEX, 1.2, cv::Scalar(255, 255, 255), 2);
    }

    cv::Mat gray, edges;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, gray, cv::Size(5, 5), 0);
    cv::Canny(gray, edges, 60, 160);

    cv::imshow("Image", img);
    cv::imshow("Gray", gray);
    cv::imshow("Edges", edges);
    cv::imwrite("output_gray.png", gray);
    cv::imwrite("output_edges.png", edges);

    std::cout << "图片尺寸: " << img.cols << " x " << img.rows
              << "，通道数: " << img.channels() << std::endl;
    std::cout << "按任意键退出..." << std::endl;
    cv::waitKey(0);
    return 0;
}