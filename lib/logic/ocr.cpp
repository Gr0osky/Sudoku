// main ocr logic
#include "opencv2/core.hpp"
#include "opencv2/core/hal/interface.h"
#include "opencv2/core/types.hpp"
#include "opencv2/geometry/2d.hpp"
#include "opencv2/imgproc.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <tesseract/publictypes.h>
#include <vector>
#include <opencv2/opencv.hpp>
#include <tesseract/baseapi.h>

using namespace std;
using namespace cv;
using namespace tesseract;

extern "C" int main_ocr(const char* imgPath, int* grid){
    if(!imgPath || !grid){
        return 0;
    }

    for(int i = 0; i < 81; i++){
        grid[i] = 0;
    }

    // the sudoku board
    vector<vector<int>> sudoku(9, vector<int>(9));

    // for character recognition (initialisation)
    TessBaseAPI *tes = new TessBaseAPI();
    tes->Init(NULL, "eng");
    tes->SetVariable("tessedit_char_whitelist", "123456789");
    tes->SetPageSegMode(tesseract::PSM_SINGLE_CHAR);

    Mat img = imread(imgPath, IMREAD_COLOR);
    if(img.empty()){
        tes->End();
        delete tes;
        return 0;
    }
    bool HighRes = (img.cols > 1000);
    cout << HighRes << endl;

    int blurSize = HighRes ? 21 : 5;
    int morphSize = HighRes ? 40 : 15;
    Mat gray;
    cvtColor(img, gray, COLOR_BGR2GRAY); // this converts the original cololred image to gray
    if(HighRes){
        GaussianBlur(gray, gray, Size(blurSize, blurSize), 0, 0); // adds blur to smooth out edgess
    }

    Mat bin;
    adaptiveThreshold(gray, bin, 255, ADAPTIVE_THRESH_GAUSSIAN_C, THRESH_BINARY_INV, HighRes ? 51 : 15, 12); // turns the image into 0s and 1s (or 0 or 255) (or black or white, whatever u like)
    // copyMakeBorder(bin, bin, 20, 20, 20, 20, BORDER_CONSTANT, Scalar(0));
    // cout << bin.rows << " " << bin.cols << endl; These are for testing purposes if we want to check borders.

    // opening image (to fill gaps, without this, the binary image might have some gaps in the sudoku grid lines which makes it harder to detect for the below contour algorihtms)
    Mat kernel = getStructuringElement(MORPH_RECT, Size(11,1));
    Mat temp, opened;
    if(HighRes){
        dilate(bin, temp, kernel, Point(-1, -1), 2);
        erode(temp, opened, kernel, Point(-1, -1), 2);
    }
    else{
        opened = bin.clone();
    }
    // finds contours (all closed figures)
    vector<vector<Point>> contours;
    findContours(opened, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    if(contours.empty()){
        tes->End();
        delete tes;
        return 0;
    }
    Mat output = img.clone();
    drawContours(output, contours, -1, Scalar(0, 255, 0), 2); // displays contours as green, we can display output using imshow to see the contours.

    int largesti = 0; // stores index of largest contour (closed figures)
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
    // we find that topLeft point has minimum x+y and bottomRight has maximum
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

    // maintaining separate images (binary one warped (opened ) for checking whether cell is empty)
    // and the warped (gray) to be fed to tesseract
    Mat warped;
    warpPerspective(bin, warped, perspTrans, Size(height, width));
    Mat debugimg = warped.clone();

    // // This is a histogram graphing technique as specified in the openCV cpp documentation,
    // // in this we store count of all the points lying on ith row in rowProjections[i] and that
    // // of all the points lying on jth column in columnProjections[j].
    vector<int> rowProjections(450);
    vector<int> columnProjections(450);

    // horizontal line extraction
    Mat horizontal;
    Mat horizontalKernel = getStructuringElement(MORPH_RECT, Size(morphSize, 1));
    morphologyEx(warped, horizontal, MORPH_OPEN, horizontalKernel);

    // same for vertical lines
    Mat vertical;
    Mat verticalKernel = getStructuringElement(MORPH_RECT, Size(1,morphSize));
    morphologyEx(warped, vertical, MORPH_OPEN, verticalKernel);

    for(int i = 0; i < 450; i++){
        for(int j = 0; j < 450; j++){
             if(horizontal.at<uchar>(i,j) > 0){
                 rowProjections[i]++;
             }
             if(vertical.at<uchar>(i,j) > 0){
                 columnProjections[j]++;
             }
        }
    }

    vector<int> rowGridLines;
    vector<int> colGridLines;

    // this is a approximation based on the fact that in the provided image even after perspective transformation,
    // the grid lines would still lie at 50 +- c where c is a reasonable constant (12 in this case below) distance from each other
    // , which can  be selected via trial and error.
    // horizontal
    for(int i = 0; i < 10; i++){
        int expected = i*50;
        int start = max(0, expected - 12);
        int end = min(449, expected + 12);

        int best = expected;
        int maxVal = -1;

        // peak
        int pStart = -1;
        int pEnd = -1;
        for(int j = start; j <= end; j++){
            if(rowProjections[j] > 20){
                if(pStart == -1) pStart = j;
                pEnd = j;
            }
        }
        best = (pStart != -1 && pEnd != -1) ? (pStart + pEnd)/2 : best;
        rowGridLines.push_back(best);
    }

    // vertical
    for(int i = 0; i < 10; i++){
        int expected = i*50;
        int start = max(0, expected - 12);
        int end = min(449, expected + 12);
        int best = expected;
        // peak
        int pStart = -1;
        int pEnd = -1;
        for(int j = start; j <= end; j++){
            if(columnProjections[j] > 20){
                if(pStart == -1) pStart = j;
                pEnd = j;
            }
        }
        best = (pStart != -1 && pEnd != -1) ? (pStart + pEnd)/2 : best;
        colGridLines.push_back(best);
    }

    // extracting cell
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            int inset = HighRes ? 4 : 2;
            Rect cell(colGridLines[j]+inset, rowGridLines[i]+inset, (colGridLines[j+1]-colGridLines[j])-(2*inset), (rowGridLines[i+1] - rowGridLines[i]) - (2*inset));
            rectangle(debugimg, cell, Scalar(128), 1);
            Mat digitCell = warped(cell);
            int count = countNonZero(digitCell); // for white cells
            if(count < 20){ // in case of empty cell
                sudoku[i][j] = 0;
                continue;
            }
            int kernelSize = digitCell.cols/12;
            if(kernelSize%2 == 0){
                kernelSize++; // to make it odd
            }
            Mat closedCell;
            Mat closeKernel = getStructuringElement(MORPH_RECT, Size(kernelSize,kernelSize));
            morphologyEx(digitCell, closedCell, MORPH_CLOSE, closeKernel);



            // cropping to digit only
            Mat digitOnlyCell = Mat::zeros(closedCell.size(), CV_8UC1);
            vector<vector<Point>> cellContours;
            vector<Vec4i> hierarchy;
            findContours(closedCell, cellContours, hierarchy, RETR_CCOMP, CHAIN_APPROX_SIMPLE);
            if(cellContours.empty()){
                sudoku[i][j] = 0;
                continue;
            }

            for(int k=0; k < cellContours.size(); k++){
                double area = contourArea(cellContours[k]);
                if(hierarchy[k][3] < 0 && area > 15){
                    int color = 255;
                    drawContours(digitOnlyCell, cellContours, k, Scalar(color), FILLED);
                }
                else if(hierarchy[k][3] >= 0 && area > 1){
                    int color = 0;
                    drawContours(digitOnlyCell, cellContours, k, Scalar(color), FILLED);
                }
            }


            Mat ocrCell;
            bitwise_not(digitOnlyCell, ocrCell);


            // reading cell using tesseract
            tes->SetImage(ocrCell.data, ocrCell.cols, ocrCell.rows, 1, ocrCell.step);
            char* outText = tes->GetUTF8Text();

            if(outText != nullptr){
                if(strlen(outText) > 0){
                    char newchr = outText[0];
                    if(newchr >= '1' && newchr <= '9'){
                        sudoku[i][j] = newchr - '0';
                    }
                    else{
                        sudoku[i][j] = 0;
                    }
                }

                delete[] outText;
            }
            else{
                sudoku[i][j] = 0;
            }
        }
    }

    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            grid[i*9+j] = sudoku[i][j];
        }
    }


    tes->End();
    delete tes;
    return 1; //success!
}
