#!/usr/bin/env bash

# Git add template files
git add .circleci ci cmake build-deps buildosx mingw msvc
git add .gitattributes .gitignore .clang-format .editorconfig .cmake-format.yaml
git add build-local-package-example.sh run-circleci-local.txt bldwin.bat bldwin.sh bldwin64.bat bldwin64.sh mod-add-new.bat mod-add-new.sh mod-rm+add.bat mod-update.bat mod-update.sh tp-add.bat tp-add.sh

git status
