
// ZBarExampleDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "ZBarExample.h"
#include "ZBarExampleDlg.h"
#include "afxdialogex.h"

#include <cv.h>  
#include <cxcore.h>  
#include <highgui.h>  

#include <stdio.h>
#include <stdlib.h>
#include <zbar.h>

using namespace std;
using namespace zbar;
using namespace cv;

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void Mat2CImage(cv::Mat *mat, CImage &img);
UINT Thread_GetImgFromCam(LPVOID lpParam);

BOOL  m_bCloseCamera = TRUE;
// 用于应用程序“关于”菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 对话框数据
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CZBarExampleDlg 对话框



CZBarExampleDlg::CZBarExampleDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CZBarExampleDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CZBarExampleDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CZBarExampleDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BTN_STOP, &CZBarExampleDlg::OnBnClickedBtnStop)
	ON_BN_CLICKED(IDC_BTN_START, &CZBarExampleDlg::OnBnClickedBtnStart)
	ON_BN_CLICKED(IDC_BTN_OPEN, &CZBarExampleDlg::OnBnClickedBtnOpen)
END_MESSAGE_MAP()


// CZBarExampleDlg 消息处理程序

BOOL CZBarExampleDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO:  在此添加额外的初始化代码

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CZBarExampleDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CZBarExampleDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CZBarExampleDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void MatToCImage(cv::Mat &mat, CImage &cImage)
{
	//create new CImage
	int width = mat.cols;
	int height = mat.rows;
	int channels = mat.channels();

	cImage.Destroy(); //clear
	cImage.Create(width, height, 8 * channels); //默认图像像素单通道占用1个字节

	//copy values
	uchar* ps;
	uchar* pimg = (uchar*)cImage.GetBits(); //A pointer to the bitmap buffer
	int step = cImage.GetPitch();

	for (int i = 0; i < height; ++i)
	{
		ps = (mat.ptr<uchar>(i));
		for (int j = 0; j < width; ++j)
		{
			if (channels == 1) //gray
			{
				*(pimg + i*step + j) = ps[j];
			}
			else if (channels == 3) //color
			{
				for (int k = 0; k < 3; ++k)
				{
					*(pimg + i*step + j * 3 + k) = ps[j * 3 + k];
				}
			}
		}
	}
}

UINT Thread_GetImgFromCam(LPVOID lpParam)
{
	CZBarExampleDlg *pThis = (CZBarExampleDlg *)lpParam;

	int iIndex = 0;
	CImage imgDst;
	CRect rect;
	pThis->GetDlgItem(IDC_STC_DISPLAY)->GetClientRect(&rect);

	cv::VideoCapture capture(0);//从摄像头读入图像 
	while (!m_bCloseCamera)
	{
		cv::Mat frame;
		capture >> frame;
		cv::Mat newframe;

		cv::Size ResImgSiz = cv::Size(rect.Width(), rect.Height());
		cv::resize(frame, newframe, ResImgSiz, CV_INTER_CUBIC);

		MatToCImage(newframe, imgDst);
		imgDst.Draw(pThis->GetDlgItem(IDC_STC_DISPLAY)->GetDC()->GetSafeHdc(), rect);

		//----------------二维码识别技术------------------------------
		ImageScanner scanner;
		scanner.set_config(ZBAR_NONE, ZBAR_CFG_ENABLE, 1);


		Mat imageGray;
		cvtColor(frame, imageGray, CV_RGB2GRAY);
		int width = imageGray.cols;
		int height = imageGray.rows;
		uchar *raw = (uchar *)imageGray.data;
		Image imageZbar(width, height, "Y800", raw, width * height);
		scanner.scan(imageZbar); //扫描条码      
		Image::SymbolIterator symbol = imageZbar.symbol_begin();
		if (imageZbar.symbol_begin() == imageZbar.symbol_end())
		{
		}
		else
		{
			iIndex++;
			if (iIndex > 999999)
			{
				iIndex = 0;
			}
			for (; symbol != imageZbar.symbol_end(); ++symbol)
			{
				char szInfo[1024];
				memset(szInfo, 0, sizeof(szInfo));

				sprintf(szInfo, "[%06d]类型:%s\r\n条码:%s\r\n", iIndex , symbol->get_type_name().c_str(), symbol->get_data().c_str());

				pThis->GetDlgItem(IDC_EDT_OUTPUT)->SetWindowText(szInfo);
			}
		}

		imageZbar.set_data(NULL, 0);
		
	}

	imgDst.Destroy();
	capture.release();

	return 0;
}

void CZBarExampleDlg::OnBnClickedBtnOpen()
{
	CFileDialog dlg(TRUE); // TRUE表示打开文件对话框
	dlg.m_ofn.lpstrFilter = _T("位图文件 (*.jpg)\0*.jpg\0所有文件 (*.*)\0*.*\0\0");
	dlg.m_ofn.lpstrTitle = _T("选择文件");
	if (dlg.DoModal() != IDOK)
	{
		return;
	}

		CString filePath = dlg.GetPathName();

		cv::Mat frame;
		frame = cv::imread(filePath.GetBuffer());

		if (frame.rows < 10 && frame.cols < 10)
		{
			AfxMessageBox("无效的图像，读取失败");
			return;
		}

		//显示图像
		{
			CRect rect;
			GetDlgItem(IDC_STC_DISPLAY)->GetClientRect(&rect);

			cv::Mat newframe;
			cv::Size ResImgSiz = cv::Size(rect.Width(), rect.Height());
			cv::resize(frame, newframe, ResImgSiz, CV_INTER_CUBIC);

			CImage imgDst;
			MatToCImage(newframe, imgDst);
			imgDst.Draw(GetDlgItem(IDC_STC_DISPLAY)->GetDC()->GetSafeHdc(), rect);
		}
		
		//二维码识别
		{
			ImageScanner scanner;
			scanner.set_config(ZBAR_NONE, ZBAR_CFG_ENABLE, 1);

			cv::Mat imageGray;
			cvtColor(frame, imageGray, CV_RGB2GRAY);
			int width = imageGray.cols;
			int height = imageGray.rows;
			uchar* raw = (uchar*)imageGray.data;
			Image imageZbar(width, height, "Y800", raw, width * height);
			scanner.scan(imageZbar); //扫描条码      

			char szInfo[1024];
			memset(szInfo, 0, sizeof(szInfo));
			Image::SymbolIterator symbol = imageZbar.symbol_begin();
			if (imageZbar.symbol_begin() != imageZbar.symbol_end())
			{
					sprintf(szInfo, "[%06d]类型:%s\r\n条码:%s\r\n", 0, symbol->get_type_name().c_str(), symbol->get_data().c_str());
					GetDlgItem(IDC_EDT_OUTPUT)->SetWindowText(szInfo);
			}
			else
			{
				sprintf(szInfo, "[%06d]未识别到条码!\r\n", 0);
				GetDlgItem(IDC_EDT_OUTPUT)->SetWindowText(szInfo);
			}
			imageZbar.set_data(NULL, 0);
		}
}


void CZBarExampleDlg::OnBnClickedBtnStop()
{
	// TODO: 在此添加控件通知处理程序代码
	m_bCloseCamera = TRUE;
	GetDlgItem(IDC_BTN_START)->EnableWindow(TRUE);
	GetDlgItem(IDC_BTN_STOP)->EnableWindow(FALSE);
}


void CZBarExampleDlg::OnBnClickedBtnStart()
{
	// TODO: 在此添加控件通知处理程序代码
	m_bCloseCamera = FALSE;
	AfxBeginThread(Thread_GetImgFromCam, this);
	GetDlgItem(IDC_BTN_START)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_STOP)->EnableWindow(TRUE);
}
