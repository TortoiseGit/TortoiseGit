// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2026 - TortoiseGit
// Copyright (C) 2007 - TortoiseSVN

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
#include "Command.h"

/**
 * \ingroup TortoiseProc
 * Renames files and folders.
 */
class ImportPatchCommand : public Command
{
public:
	ImportPatchCommand()
	{
		// the repository is derived from /droptarget (or chosen by the user) in Execute(), not from the passed paths
		m_pathRequirement = PathRequirement::MayTakePath;
	}

	/**
	 * Executes the command.
	 */
	bool			Execute() override;
};


