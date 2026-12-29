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

#pragma once

#include "Git.h"
#include "GitRev.h"
#include "GitDiff.h"

struct GitDiffFileInfo
{
	CString filename;
	CString title;
	CString path;
	CGitHash hash;
};
struct GitDiffRequest
{
	GitDiffFileInfo oldFile;
	GitDiffFileInfo newFile;
	bool alternativeTool = false;
	int jumpToLine = 0;
};

struct SubmoduleDiffRequest
{
	CString path;
	bool workingCopy = false;
	CGitHash oldHash;
	CString oldSubject;
	bool oldOK = false;
	CGitHash newHash;
	CString newSubject;
	bool newOK = false;
	bool dirty = false;
	CGitDiff::ChangeType changeType = CGitDiff::ChangeType::Unknown;
};

class IGitDiffUI
{
public:
	virtual ~IGitDiffUI() = default;
	// True if the viewer was successfully started, already shows error message in case of error
	virtual bool LaunchDiff(const GitDiffRequest& request) = 0;
	virtual bool ConfirmSubmoduleUpdate(HWND parent) = 0;
	virtual void UpdateSubmodule(const CString& directory) = 0;
	virtual bool ConfirmMissingFile(HWND parent, const CString& filename) = 0;
	virtual bool SelectFile(CString& filename) = 0;
	virtual bool ShowSubmoduleDiff(HWND parent, const SubmoduleDiffRequest& request) = 0;
	virtual void ShowCommitDiff(HWND parent, const CTGitPath* path, const GitRev& oldRev, const GitRev& newRev) = 0;
	virtual void ShowCommitDiff(HWND parent, const CTGitPath* path, const CString& oldRev, const CString& newRev) = 0;
	// True if blobs of files are missing in a partial clone and a fetch was started; it runs retry when done and shows its error
	virtual bool FetchMissingBlobsInBackground(HWND parent, const std::vector<std::pair<CGitHash, CTGitPath>>& files, std::function<std::expected<void, CString>()> retry) = 0;
};

IGitDiffUI& GetDefaultGitDiffUI();
