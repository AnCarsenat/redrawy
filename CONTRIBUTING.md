<!--
SPDX-FileCopyrightText: 2025 None

SPDX-License-Identifier: CC-BY-SA-4.0
-->

# Contributing to Drawy
Thank you for taking the time to contribute. All contributions are valued, and we welcome ideas, fixes, improvements, and discussions. This guide explains how to participate effectively and respectfully.

If you enjoy the project but cannot contribute code, you can still support it:

* Star the repository
* Share it with others
* Mention it in related projects or discussions

## Table of Contents
* [I Want To Contribute](#i-want-to-contribute)
* [Reporting Bugs](#reporting-bugs)
* [Suggesting Enhancements](#suggesting-enhancements)
* [Your First Code Contribution](#your-first-code-contribution)
* [Improving the Documentation](#improving-the-documentation)
* [Merge Requests](#merge-requests)
* [AI Contributions](#ai-contributions)
* [Style Guidelines](#style-guidelines)
* [Commit Messages](#commit-messages)
* [Attribution](#attribution)

## I Want To Contribute
When contributing, ensure that all submitted work is your own and can be distributed under the project license.
If you want to discuss ideas or ask questions, open an [issue](../../issues).

## Reporting Bugs
Report bugs of this fork in the [issues of this repository](../../issues), not to KDE. Before filing a report:

* Confirm the issue occurs on the latest version
* Search existing issues
* Collect details such as OS, compiler version, steps to reproduce, and any relevant output

In the report:

* Describe what you expected to happen and what actually happened
* Provide reproducible steps and all collected information

If the bug also happens in the original Drawy, it can be reported on [KDE Bugzilla](https://bugs.kde.org/enter_bug.cgi?product=drawy) as well.

## Suggesting Enhancements
Before proposing an enhancement, confirm it does not already exist.

To suggest one, open an [issue](../../issues) with a clear title. Explain the motivation, expected behavior and current limitations, and include examples or screenshots if relevant.

## Your First Code Contribution
* Check the open [issues](../../issues)
* Ask questions if anything is unclear

## Improving the Documentation
Documentation improvements are welcome. Update or extend documentation when you modify behavior or add new features.

## Merge Requests
* Open an issue first for large changes. Small fixes can go straight to a pull request.
* Ensure the project builds without warnings.
* Add tests where appropriate.

## AI Contributions
AI-assisted development is welcome here, for code, tests, documentation, issues and pull requests.

* Say that you used AI, and for what. A `Co-Authored-By` line in the commit is enough.
* You are responsible for what you submit. Read the change and test it before opening a pull request.
* Say what was tested and how, and what was not. Do not claim tests that were not run.
* Keep changes small and focused, and add tests where appropriate.
* AI output has to follow the same style and licensing rules as everything else.

These rules only apply to this fork. [KDE's Drawy](https://invent.kde.org/graphics/drawy) has its own, much stricter rules about AI. Do not send AI-assisted changes from here to KDE without following them.

## Style Guidelines
### C++ Code
* Format all C++ code with `clang-format` before submitting (you can use the repository's `pre-commit` hooks; see [README-pre-commit.md](README-pre-commit.md)).
* Always use brace initialization such as `int a{5}`.
* Use smart pointers instead of raw pointers.
* Write clear and descriptive variable names.
* Add comments that help explain the intent behind code.
* Do not use [magic numbers](https://stackoverflow.com/a/47902).

### Licensing
* New source files must include REUSE-compliant license headers at the top.

## Commit Messages
Use the Conventional Commits standard.
See [https://www.conventionalcommits.org](https://www.conventionalcommits.org)

## Attribution
This guide takes inspiration from [contributing.md](https://contributing.md).
