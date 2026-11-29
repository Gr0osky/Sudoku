#include "opencv2/core.hpp"
#include "opencv2/core/base.hpp"
#include "opencv2/core/types.hpp"
#include "opencv2/geometry/2d.hpp"
#include "opencv2/imgproc.hpp"
#include <iostream>
#include <tesseract/publictypes.h>
#include <vector>
#include <opencv2/opencv.hpp>
#include <tesseract/baseapi.h>

using namespace std;
using namespace cv;
using namespace tesseract;

int main(){

    vector<vector<int>> sudoku(9, vector<int>(9));

    // for character recognition
    TessBaseAPI *tes = new TessBaseAPI();
    tes->Init(NULL, "eng");
    tes->SetVariable("tessedit_char_whitelist", "123456789");
    tes->SetPageSegMode(tesseract::PSM_SINGLE_CHAR);

    Mat img = imread("./test/test2.jpg", IMREAD_COLOR);
    Mat gray;
    cvtColor(img, gray, COLOR_BGR2GRAY); // this converts the original cololred image to gray
    GaussianBlur(gray, gray, Size(21, 21), 0, 0); // adds blur to smooth out edges
    Mat bin;
    adaptiveThreshold(gray, bin, 255, ADAPTIVE_THRESH_GAUSSIAN_C, THRESH_BINARY_INV, 51, 12); // turns the image into 0s and 1s (or 0 or 255) (or black or white, whatever u like)
    // copyMakeBorder(bin, bin, 20, 20, 20, 20, BORDER_CONSTANT, Scalar(0));
    // cout << bin.rows << " " << bin.cols << endl; These are for testing purposes if we want to check borders.

    // opening image (to fill gaps, without this, the binary image might have some gaps in the sudoku grid lines which makes it harder to detect for the below contour algorihtms)
    Mat kernel = getStructuringElement(MORPH_RECT, Size(11,1));
    Mat temp, opened;
    dilate(bin, temp, kernel, Point(-1, -1), 2);
    erode(temp, opened, kernel, Point(-1, -1), 2);

    // finds contours (all closed figures)
    vector<vector<Point>> contours;
    findContours(opened, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    Mat output = img.clone();
    drawContours(output, contours, -1, Scalar(0, 255, 0), 2); // displays contours as green, we can display output using imshow to see the contours.

    int largesti = 0; // stores index of largest contour
    double largestA = 0; // area of largest contour

    for(int i = 0; i < contours.size(); i++){
        double area = contourArea(contours[i]);
        if(area < 100) continue;
        if(area > largestA){
            largesti = i;
            largestA = area;
        }

    }

    int width = 450;
    int height = 450;
    vector<Point> largest = contours[largesti];

    // basic algorithm for finiding edge points of the contour so that it can be rotated using getPerpectiveTransform() function
    // By basic intuition or analysing the coordinates in an image,
    // we fine that topLeft point has minimum x+y and bottomRight has maximum
    // similarly topRight has maximum x-y and bottomLeft has minimum
    int maxS = -999999999;
    Point topLi;
    int minS = 999999999;
    Point botRi;
    int maxD = -999999999;
    Point topRi;
    int minD = 999999999;
    Point botLi;

    for(int i = 0; i < largest.size(); i++){
        int sum  = largest[i].x + largest[i].y;
        int diff = largest[i].x - largest[i].y;

        if(sum > maxS){
            maxS = sum;
            botRi = Point2f(largest[i].x, largest[i].y);
        }
        if(sum < minS){
            minS = sum;
            topLi = Point2f(largest[i].x, largest[i].y);
        }
        if(diff > maxD){
            maxD = diff;
            topRi = Point2f(largest[i].x, largest[i].y);
        }
        if(diff < minD){
            minD = diff;
            botLi = Point2f(largest[i].x, largest[i].y);
        }
    }

    vector<Point2f> srcPoints = {topLi, topRi, botRi, botLi};
    vector<Point2f> dstPoints = {Point2f(0,0), Point2f(width-1,0), Point2f(width-1, height-1), Point2f(0, height-1)};

    Mat perspTrans = getPerspectiveTransform(srcPoints, dstPoints); // rotates img so a straight image can be feeded to tesseract ocr

    Mat warped;
    warpPerspective(opened, warped, perspTrans, Size(height, width)); // crops

    int cellW = warped.cols/9;
    int cellH = warped.rows/9;

    // extracting cell
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            Rect cell(j*cellW, i*cellH, cellW, cellH);
            Mat cellMat = warped(cell);

            Rect digitOnlyRect(5,5,cellW-10,cellH-10);
            Mat digitCell = cellMat(digitOnlyRect);

            int count = countNonZero(digitCell); // for white cells
            if(count < 30){ // in case of empty cell
                sudoku[i][j] = 0;
                continue;
            }

            // reading cell using tesseract
            tes->SetImage(digitCell.data, digitCell.cols, digitCell.rows, 1, digitCell.step);
            char* outText = tes->GetUTF8Text();

            if(outText != nullptr && strlen(outText) > 0){
                char newchr = outText[0];
                if(newchr >= '1' && newchr <= '9'){
                    sudoku[i][j] = newchr - '0';
                }
                else{
                    sudoku[i][j] = 0;
                }
                delete[] outText;
            }
            else{
                sudoku[i][j] = 0;
            }
        }
    }

    for(auto &i : sudoku){
        for(auto &j: i){
            cout << j << " ";
        }
        cout << endl;
    }

    namedWindow("Opened", WINDOW_NORMAL);
    resizeWindow("Opened", 1200, 800);
    imshow("Opened", warped);
    while(true){
        int key = waitKey(0);

        if(key==27){ // escape
            break;
        }
    }
    tes->End();
    delete tes;
    destroyAllWindows();
}
