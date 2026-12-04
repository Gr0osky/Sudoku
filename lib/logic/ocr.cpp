#include "opencv2/core.hpp"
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

int main(){

    // the sudoku board
    vector<vector<int>> sudoku(9, vector<int>(9));

    // for character recognition (initialisation)
    TessBaseAPI *tes = new TessBaseAPI();
    tes->Init(NULL, "eng");
    tes->SetVariable("tessedit_char_whitelist", "123456789");
    tes->SetPageSegMode(tesseract::PSM_SINGLE_CHAR);

    Mat img = imread("./test/test.jpg", IMREAD_COLOR);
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

    // clustering algorith mthat didnt work, ill try to work upon this.
    // // This is a histogram graphing technique as specified in the openCV cpp documentation,
    // // in this we store count of all the points lying on ith row in rowProjections[i] and that
    // // of all the points lying on jth column in columnProjections[j].
    // vector<int> rowProjections(450);
    // vector<int> columnProjections(450);

    // // horizontal line extraction
    // Mat horizontal;
    // Mat horizontalKernel = getStructuringElement(MORPH_RECT, Size(40, 1));
    // morphologyEx(warped, horizontal, MORPH_OPEN, horizontalKernel);

    // // same for vertical lines
    // Mat vertical;
    // Mat verticalKernel = getStructuringElement(MORPH_RECT, Size(1,40));
    // morphologyEx(warped, vertical, MORPH_OPEN, verticalKernel);

    // for(int i = 0; i < 450; i++){
    //     for(int j = 0; j < 450; j++){
    //          if(horizontal.at<uchar>(i,j) > 0){
    //              rowProjections[i]++;
    //          }
    //          if(vertical.at<uchar>(i,j) > 0){
    //              columnProjections[j]++;
    //          }
    //     }
    // }

    // bool insideCluster = false;
    // int maxVal = 0; // maximum value row/col for each cluster
    // int maxVali = 0;
    // vector<int> rowGridLines; // stores row number of each row Line
    // vector<int> colGridLines;
    // // horizontal
    // for(int i = 0; i < 450; i++){
    //     if(rowProjections[i] > 50){
    //         insideCluster = true;
    //         maxVal = max(maxVal, rowProjections[i]);
    //         if(maxVal == rowProjections[i]){
    //             maxVali = i;
    //         }
    //     }
    //     else{
    //         if(insideCluster == true){
    //             rowGridLines.push_back(maxVali);

    //         }
    //         maxVal = 0;
    //         maxVali = 0;
    //         insideCluster = false;
    //     }
    // }
    // if(insideCluster){
    //     rowGridLines.push_back(maxVali);
    // }
    // // veritcal
    // insideCluster = false;
    // maxVal = 0;
    // maxVali = 0;
    // for(int i = 0; i < 450; i++){
    //     if(columnProjections[i] > 90){
    //         insideCluster = true;
    //         maxVal = max(maxVal, columnProjections[i]);
    //         if(maxVal == columnProjections[i]){
    //             maxVali = i;
    //         }
    //     }
    //     else{
    //         if(insideCluster == true){
    //             colGridLines.push_back(maxVali);
    //         }
    //         maxVal = 0;
    //         maxVali = 0;
    //         insideCluster = false;
    //     }

    // }
    // if(insideCluster){
    //     colGridLines.push_back(maxVali);
    // }
    // cout << "Horizontal Projections: \n";
    // for(int i = 0; i < 450; i++){
    //     if(rowProjections[i] > 0){
    //         cout << i << ": " << rowProjections[i] << '\n';
    //     }
    // }
    // cout << "Vertical Projections: \n";
    // for(int i = 0; i < 450; i++){
    //     if(columnProjections[i] > 0){
    //         cout << i << ": " << columnProjections[i] << '\n';
    //     }
    // }
    // cout << "Hoirzontal max: " << *max_element(rowProjections.begin(), rowProjections.end()) << endl;
    // cout << "Vertical max: " << *max_element(columnProjections.begin(), columnProjections.end()) << endl;
    // cout << "count check: " << rowGridLines.size() << ' ' << colGridLines.size() << '\n';
    // if(rowGridLines.size() != 10 || colGridLines.size() != 10){
    //     cerr << "couldnt find proper grids" << endl;
    //     tes->End();
    //     delete tes;
    //     return 1;
    // }

    // simple division into 50-50 px divisions (quite approximate)
    vector<int> rowGridLines(10);
    vector<int> colGridLines(10);
    for(int i = 0; i < 10; i++){
        rowGridLines[i] = i*50;
        colGridLines[i] = i*50;
    }
    // extracting cell
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            int inset = 4;
            Rect cell(colGridLines[j]+inset, rowGridLines[i]+inset, (colGridLines[j+1]-colGridLines[j])-(2*inset), (rowGridLines[i+1] - rowGridLines[i]) - (2*inset));
            rectangle(debugimg, cell, Scalar(128), 1);
            Mat digitCell = warped(cell);
            Mat ocrCell;
            bitwise_not(digitCell, ocrCell);
            int count = countNonZero(digitCell); // for white cells
            if(count < 40){ // in case of empty cell
                sudoku[i][j] = 0;
                continue;
            }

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

    for(auto &i : sudoku){
        for(auto &j: i){
            cout << j << " ";
        }
        cout << endl;
    }

    namedWindow("Opened", WINDOW_NORMAL);
    resizeWindow("Opened", 1200, 800);
    imshow("Opened", debugimg);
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
