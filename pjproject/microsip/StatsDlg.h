/*
 * SMART SIP / MicroSIPQ addition: "Stats" tab.
 * Top pane: ports this app has open (SIP listeners + RTP/RTCP of active calls).
 * Bottom pane: live feed of everything pjsua writes to the log file (mIRC "Status" style).
 * GPL v2 or later, same as MicroSIP.
 */
#pragma once

#include "resource.h"
#include "global.h"
#include "BaseDialog.h"

// Called by pjsua for every log line (any thread). Safe to call before the tab exists.
void StatsLogCallback(int level, const char* data, int len);

// Compact one-line media summary for the status bar, e.g. "opus 24 kHz, unencrypted, RTP 4002/4003". Empty if no active audio.
CString StatsCallSummary(int call_id);

class StatsDlg :
    public CBaseDialog
{
public:
    StatsDlg(CWnd* pParent = NULL);
    ~StatsDlg();
    enum { IDD = IDD_STATS };

    void TabFocusSet() override {};
    bool GotoTab(int i) { return false; };
    void ProcessCommand(CString str) override {};

protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnBnClickedOk();
    afx_msg void OnBnClickedCancel();
    afx_msg void OnBnClickedClear();
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()

private:
    void RefreshPorts();
    void DrainFeed();

    CListCtrl m_list;
    CEdit m_feed;
    CFont m_font;
    bool m_fontCreated = false;
};
