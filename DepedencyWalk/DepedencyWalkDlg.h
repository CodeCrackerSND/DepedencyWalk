
// DepedencyWalkDlg.h : header file
//

#pragma once


// CDepedencyWalkDlg dialog
class CDepedencyWalkDlg : public CDialogEx
{
// Construction
public:
	CDepedencyWalkDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DEPEDENCYWALK_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	virtual void OnDropFiles(HDROP hDropInfo); // Declare the drop handler
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedButton1();
	afx_msg void OnBnClickedButton2();
	void walkImports(char* fulldllName, int currentDepth);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	bool ContainsExportTable64(HMODULE hModule, int ordinal, char* fname);
	bool ContainsExportTable32(HMODULE hModule, int ordinal, char* fname);
};
