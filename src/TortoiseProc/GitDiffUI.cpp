// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2026 - TortoiseGit

// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//

#include "stdafx.h"
#include "GitDiffUI.h"

#ifdef TGIT_TESTS_ONLY
IGitDiffUI& GetDefaultGitDiffUI()
{
	throw std::logic_error("CGitDiff test must inject IGitDiffUI");
}
#else
#include "TortoiseProc.h"
#include "AppUtils.h"
#include "MessageBox.h"
#include "FileDiffDlg.h"
#include "SubmoduleDiffDlg.h"
#include "resource.h"
#include "CmdLineParser.h"

class GitDiffUI final : public IGitDiffUI
{
public:
	bool LaunchDiff(const GitDiffRequest& r) override
	{
		return CAppUtils::StartExtDiff(r.oldFile.filename, r.newFile.filename, r.oldFile.title, r.newFile.title,
			r.oldFile.path, r.newFile.path, r.oldFile.hash, r.newFile.hash,
			CAppUtils::DiffFlags().AlternativeTool(r.alternativeTool), r.jumpToLine);
	}
	bool ConfirmSubmoduleUpdate(HWND parent) override
	{
		return CMessageBox::Show(parent, IDS_SUBMODULE_EMPTYDIFF, IDS_APPNAME, 1, IDI_QUESTION, IDS_MSGBOX_YES, IDS_MSGBOX_NO) == 1;
	}
	void UpdateSubmodule(const CString& directory) override
	{
		CAppUtils::RunTortoiseGitProc(L"/command:subupdate /bkpath:" + CCmdLineParser::EscapeValue(directory));
	}
	bool ConfirmMissingFile(HWND parent, const CString& filename) override
	{
		CString sMsg;
		sMsg.Format(IDS_PROC_DIFFERROR_FILENOTINWORKINGTREE, static_cast<LPCWSTR>(filename));
		return ::MessageBox(parent, sMsg, L"TortoiseGit", MB_ICONEXCLAMATION | MB_YESNO) == IDYES;
	}
	bool SelectFile(CString& filename) override
	{
		return CCommonAppUtils::FileOpenSave(filename, nullptr, IDS_SELECTFILE, IDS_COMMONFILEFILTER, true);
	}
	bool ShowSubmoduleDiff(HWND parent, const SubmoduleDiffRequest& r) override
	{
		CSubmoduleDiffDlg dlg(GetParentCWnd(parent));
		dlg.SetDiff(r.path, r.workingCopy, r.oldHash, r.oldSubject, r.oldOK, r.newHash, r.newSubject, r.newOK, r.dirty, r.changeType);
		dlg.DoModal();
		return dlg.IsRefresh();
	}
	void ShowCommitDiff(HWND parent, const CTGitPath* path, const GitRev& oldRev, const GitRev& newRev) override
	{
		CFileDiffDlg dlg(GetParentCWnd(parent));
		dlg.SetDiff(path, oldRev, newRev);
		dlg.DoModal();
	}
	void ShowCommitDiff(HWND parent, const CTGitPath* path, const CString& oldRev, const CString& newRev) override
	{
		CFileDiffDlg dlg(GetParentCWnd(parent));
		dlg.SetDiff(path, oldRev, newRev);
		dlg.DoModal();
	}
	bool FetchMissingBlobsInBackground(HWND parent, const std::vector<std::pair<CGitHash, CTGitPath>>& files, std::function<std::expected<void, CString>()> retry) override
	{
		return CAppUtils::FetchMissingBlobsInBackground(parent, files, [parent, retry] {
			if (const auto ret = retry(); !ret)
				::MessageBox(parent, ret.error(), L"TortoiseGit", MB_ICONERROR);
		});
	}
};

IGitDiffUI& GetDefaultGitDiffUI()
{
	static GitDiffUI ui;
	return ui;
}
#endif // TGIT_TESTS_ONLY
