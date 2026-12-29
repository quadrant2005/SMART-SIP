/*
 * SMART SIP / MicroSIPQ addition: "Stats" tab. GPL v2 or later.
 */
#include "stdafx.h"
#include "StatsDlg.h"
#include "microsip.h"
#include "settings.h"
#include <pjsua-lib/pjsua.h>
#include <pjmedia/transport_srtp.h>
#include "MainDlg.h"
#include <deque>
#include <string>

// ---------------------------------------------------------------- log queue
static CRITICAL_SECTION g_statsCs;
static bool g_statsCsInit = false;
static std::deque<std::string> g_statsQueue;
static const size_t STATS_QUEUE_MAX = 5000;

static void StatsInitCs()
{
    if (!g_statsCsInit) {
        InitializeCriticalSection(&g_statsCs);
        g_statsCsInit = true;
    }
}

void StatsLogCallback(int level, const char* data, int len)
{
    (void)level;
    if (!data || len <= 0) return;
    StatsInitCs(); // first call is during pjsua_init on the UI thread
    while (len > 0 && (data[len - 1] == '\n' || data[len - 1] == '\r')) len--;
    EnterCriticalSection(&g_statsCs);
    g_statsQueue.push_back(std::string(data, len));
    if (g_statsQueue.size() > STATS_QUEUE_MAX) g_statsQueue.pop_front();
    LeaveCriticalSection(&g_statsCs);
}

static CString PjToCString(const pj_str_t& s)
{
    if (!s.ptr || s.slen <= 0) return CString();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.ptr, (int)s.slen, NULL, 0);
    CString out;
    if (n > 0) {
        MultiByteToWideChar(CP_UTF8, 0, s.ptr, (int)s.slen, out.GetBuffer(n), n);
        out.ReleaseBuffer(n);
    }
    return out;
}

enum { STATS_TIMER = 1 };

// ---------------------------------------------------------------- dialog
StatsDlg::StatsDlg(CWnd* pParent)
    : CBaseDialog(StatsDlg::IDD, pParent)
{
    StatsInitCs();
    Create(IDD, pParent);
}

StatsDlg::~StatsDlg()
{
}

BEGIN_MESSAGE_MAP(StatsDlg, CBaseDialog)
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDOK, OnBnClickedOk)
    ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
    ON_BN_CLICKED(IDC_STATS_CLEAR, OnBnClickedClear)
END_MESSAGE_MAP()

void StatsDlg::DoDataExchange(CDataExchange* pDX)
{
    CBaseDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_STATS_PORTS, m_list);
    DDX_Control(pDX, IDC_STATS_FEED, m_feed);
}

BOOL StatsDlg::OnInitDialog()
{
    CBaseDialog::OnInitDialog();

    AutoMove(IDC_STATS_PORTS, 0, 0, 100, 0);
    AutoMove(IDC_STATS_FEED, 0, 0, 100, 100);
    AutoMove(IDC_STATS_CLEAR, 0, 100, 0, 0);
    AutoMove(IDC_STATS_PAUSE, 0, 100, 0, 0);

    m_list.SetExtendedStyle(m_list.GetExtendedStyle() | LVS_EX_FULLROWSELECT);
    m_list.InsertColumn(0, _T("Port / item"), LVCFMT_LEFT, 80);
    m_list.InsertColumn(1, _T("Address"), LVCFMT_LEFT, 120);
    m_list.InsertColumn(2, _T("Details"), LVCFMT_LEFT, 300);

    LOGFONT lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -MulDiv(8, dpiY > 0 ? dpiY : 96, 72);
    lf.lfCharSet = DEFAULT_CHARSET;
    lstrcpy(lf.lfFaceName, _T("Consolas"));
    if (m_font.CreateFontIndirect(&lf)) {
        m_fontCreated = true;
        m_feed.SetFont(&m_font);
    }
    m_feed.SetLimitText(0x7FFFFFFE);

    SetTimer(STATS_TIMER, 500, NULL);
    return TRUE;
}

void StatsDlg::OnDestroy()
{
    KillTimer(STATS_TIMER);
    CBaseDialog::OnDestroy();
}

void StatsDlg::OnBnClickedOk() {}

void StatsDlg::OnBnClickedCancel()
{
    mainDlg->ShowWindow(SW_HIDE);
}

void StatsDlg::OnBnClickedClear()
{
    m_feed.SetWindowText(_T(""));
}

void StatsDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == STATS_TIMER && IsWindowVisible()) {
        static int tick = 0;
        DrainFeed();
        if ((tick++ & 1) == 0) RefreshPorts(); // ports once a second
    }
    CBaseDialog::OnTimer(nIDEvent);
}

void StatsDlg::DrainFeed()
{
    CButton* pause = (CButton*)GetDlgItem(IDC_STATS_PAUSE);
    if (pause && pause->GetCheck()) return; // lines stay queued while paused

    std::deque<std::string> local;
    EnterCriticalSection(&g_statsCs);
    local.swap(g_statsQueue);
    LeaveCriticalSection(&g_statsCs);
    if (local.empty()) return;

    CString chunk;
    for (size_t i = 0; i < local.size(); i++) {
        const std::string& s = local[i];
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
        if (n <= 0) n = 0;
        CString w;
        if (n > 0) {
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.GetBuffer(n), n);
            w.ReleaseBuffer(n);
        }
        w.Replace(_T("\r\n"), _T("\n"));
        w.Replace(_T("\r"), _T("\n"));
        w.Replace(_T("\n"), _T("\r\n"));
        chunk += w;
        chunk += _T("\r\n");
    }

    // keep the control to a sane size
    int total = m_feed.GetWindowTextLength();
    if (total > 400000) {
        m_feed.SetSel(0, total - 200000);
        m_feed.ReplaceSel(_T(""));
        total = m_feed.GetWindowTextLength();
    }
    // only follow the tail if the user has not scrolled up
    SCROLLINFO si;
    ZeroMemory(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    bool follow = true;
    if (m_feed.GetScrollInfo(SB_VERT, &si)) {
        follow = ((int)(si.nPos + si.nPage) >= si.nMax - 1) || si.nPage == 0;
    }
    int selS, selE;
    m_feed.GetSel(selS, selE);
    m_feed.SetRedraw(FALSE);
    m_feed.SetSel(total, total);
    m_feed.ReplaceSel(chunk);
    if (follow) {
        m_feed.LineScroll(m_feed.GetLineCount());
        m_feed.SendMessage(WM_VSCROLL, SB_BOTTOM, 0);
    }
    m_feed.SetRedraw(TRUE);
    m_feed.Invalidate();
}

void StatsDlg::RefreshPorts()
{
    if (!is_pjsua_running()) {
        m_list.DeleteAllItems();
        m_list.InsertItem(0, _T("SIP engine"));
        m_list.SetItemText(0, 2, _T("not running"));
        return;
    }

    struct Row { CString a, b, c; };
    std::deque<Row> rows;

    // SIP listeners
    pjsua_transport_id tids[16];
    unsigned tcnt = _countof(tids);
    if (pjsua_enum_transports(tids, &tcnt) == PJ_SUCCESS) {
        for (unsigned i = 0; i < tcnt; i++) {
            pjsua_transport_info ti;
            if (pjsua_transport_get_info(tids[i], &ti) != PJ_SUCCESS) continue;
            Row r;
            r.a = _T("SIP ") + PjToCString(ti.type_name);
            CString host = PjToCString(ti.local_name.host);
            r.b.Format(_T("%s:%d"), (LPCTSTR)host, (int)ti.local_name.port);
            r.c = PjToCString(ti.info);
            if (r.c.IsEmpty()) r.c = _T("listening");
            else r.c = _T("listening  ") + r.c;
            rows.push_back(r);
        }
    }

    // media of active calls
    pjsua_call_id cids[PJSUA_MAX_CALLS];
    unsigned ccnt = PJSUA_MAX_CALLS;
    if (pjsua_enum_calls(cids, &ccnt) == PJ_SUCCESS) {
        for (unsigned c = 0; c < ccnt; c++) {
            pjsua_call_info ci;
            if (pjsua_call_get_info(cids[c], &ci) != PJ_SUCCESS) continue;
            for (unsigned m = 0; m < ci.media_cnt; m++) {
                if (ci.media[m].status != PJSUA_CALL_MEDIA_ACTIVE) continue;
                bool video = (ci.media[m].type == PJMEDIA_TYPE_VIDEO);
                bool audio = (ci.media[m].type == PJMEDIA_TYPE_AUDIO);
                if (!video && !audio) continue;

                Row r;
                r.a.Format(_T("%s call %d"), video ? _T("Video") : _T("Audio"), (int)cids[c]);

                pjmedia_transport_info mti;
                pjmedia_transport_info_init(&mti);
                CString srtp = _T("unencrypted");
                if (pjsua_call_get_med_transport_info(cids[c], m, &mti) == PJ_SUCCESS) {
                    char ipa[PJ_INET6_ADDRSTRLEN + 16];
                    int rtpPort = (int)pj_sockaddr_get_port(&mti.sock_info.rtp_addr_name);
                    int rtcpPort = (int)pj_sockaddr_get_port(&mti.sock_info.rtcp_addr_name);
                    pj_sockaddr_print(&mti.sock_info.rtp_addr_name, ipa, sizeof(ipa), 0);
                    r.b.Format(_T("%S  RTP %d / RTCP %d"), ipa, rtpPort, rtcpPort);
                    for (unsigned s = 0; s < mti.specific_info_cnt; s++) {
                        if (mti.spc_info[s].type == PJMEDIA_TRANSPORT_TYPE_SRTP) {
                            const pjmedia_srtp_info* si = (const pjmedia_srtp_info*)mti.spc_info[s].buffer;
                            if (si && si->active) srtp = _T("SRTP");
                        }
                    }
                }

                CString codec;
                pjsua_stream_info psi;
                if (pjsua_call_get_stream_info(cids[c], m, &psi) == PJ_SUCCESS) {
                    char rem[PJ_INET6_ADDRSTRLEN + 16];
                    if (psi.type == PJMEDIA_TYPE_AUDIO) {
                        codec.Format(_T("%s @ %d kHz"), (LPCTSTR)PjToCString(psi.info.aud.fmt.encoding_name),
                            (int)(psi.info.aud.fmt.clock_rate / 1000));
                        pj_sockaddr_print(&psi.info.aud.rem_addr, rem, sizeof(rem), 3);
                    }
                    else if (psi.type == PJMEDIA_TYPE_VIDEO) {
                        codec = PjToCString(psi.info.vid.codec_info.encoding_name);
                        pj_sockaddr_print(&psi.info.vid.rem_addr, rem, sizeof(rem), 3);
                    }
                    else rem[0] = 0;
                    CString remote(rem);
                    r.c.Format(_T("%s, %s, remote %s"), (LPCTSTR)codec, (LPCTSTR)srtp, (LPCTSTR)remote);
                }
                else {
                    r.c = srtp;
                }
                rows.push_back(r);
            }
        }
    }

    // rebuild only if something changed (avoids flicker / losing selection)
    bool same = ((int)rows.size() == m_list.GetItemCount());
    for (size_t i = 0; same && i < rows.size(); i++) {
        if (m_list.GetItemText((int)i, 0) != rows[i].a ||
            m_list.GetItemText((int)i, 1) != rows[i].b ||
            m_list.GetItemText((int)i, 2) != rows[i].c) same = false;
    }
    if (same) return;
    m_list.SetRedraw(FALSE);
    m_list.DeleteAllItems();
    for (size_t i = 0; i < rows.size(); i++) {
        int idx = m_list.InsertItem((int)i, rows[i].a);
        m_list.SetItemText(idx, 1, rows[i].b);
        m_list.SetItemText(idx, 2, rows[i].c);
    }
    m_list.SetColumnWidth(0, LVSCW_AUTOSIZE);
    m_list.SetColumnWidth(1, LVSCW_AUTOSIZE);
    m_list.SetColumnWidth(2, LVSCW_AUTOSIZE);
    m_list.SetRedraw(TRUE);
}

// ---------------------------------------------------------------- status bar summary
CString StatsCallSummary(int call_id)
{
    CString out;
    if (!is_pjsua_running() || call_id < 0) return out;
    pjsua_call_info ci;
    if (pjsua_call_get_info((pjsua_call_id)call_id, &ci) != PJ_SUCCESS) return out;
    for (unsigned m = 0; m < ci.media_cnt; m++) {
        if (ci.media[m].type != PJMEDIA_TYPE_AUDIO || ci.media[m].status != PJSUA_CALL_MEDIA_ACTIVE) continue;
        CString codec;
        pjsua_stream_info psi;
        if (pjsua_call_get_stream_info((pjsua_call_id)call_id, m, &psi) == PJ_SUCCESS && psi.type == PJMEDIA_TYPE_AUDIO) {
            codec.Format(_T("%s %d kHz"), (LPCTSTR)PjToCString(psi.info.aud.fmt.encoding_name),
                (int)(psi.info.aud.fmt.clock_rate / 1000));
        }
        CString srtp = _T("unencrypted");
        CString ports;
        pjmedia_transport_info mti;
        pjmedia_transport_info_init(&mti);
        if (pjsua_call_get_med_transport_info((pjsua_call_id)call_id, m, &mti) == PJ_SUCCESS) {
            ports.Format(_T("RTP %d/%d"), (int)pj_sockaddr_get_port(&mti.sock_info.rtp_addr_name),
                (int)pj_sockaddr_get_port(&mti.sock_info.rtcp_addr_name));
            for (unsigned s = 0; s < mti.specific_info_cnt; s++) {
                if (mti.spc_info[s].type == PJMEDIA_TRANSPORT_TYPE_SRTP) {
                    const pjmedia_srtp_info* si = (const pjmedia_srtp_info*)mti.spc_info[s].buffer;
                    if (si && si->active) srtp = _T("SRTP");
                }
            }
        }
        out = codec;
        if (!out.IsEmpty()) out += _T(", ");
        out += srtp;
        if (!ports.IsEmpty()) out += _T(", ") + ports;
        break;
    }
    return out;
}
