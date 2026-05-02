@echo off
chcp 65001
setlocal enabledelayedexpansion

:: ========== 请在这里修改你的信息 ==========
set GIT_USER_NAME=xuhuitttt
set GIT_USER_EMAIL=897774299@qq.com
set GIT_REMOTE_URL=https://github.com/xuhuitttt/PY32Dmo.git
set COMMIT_MSG=首次提交：上传PY32系列Demo项目
:: ==========================================

echo ==========================================
echo 正在初始化Git仓库并提交代码到GitHub
echo ==========================================

:: 配置Git用户信息
git config --global user.name "%GIT_USER_NAME%"
git config --global user.email "%GIT_USER_EMAIL%"

:: 初始化本地仓库（如果还没初始化）
if not exist .git (
    git init
    echo Git仓库初始化完成
) else (
    echo 检测到已存在Git仓库，跳过初始化
)

:: 添加所有文件到暂存区（会自动遵守.gitignore规则）
git add .

:: 提交文件（如果有修改）
git commit -m "%COMMIT_MSG%"

:: 关联远程仓库（如果还没关联）
git remote -v | findstr "origin" >nul
if %errorlevel% neq 0 (
    git remote add origin %GIT_REMOTE_URL%
    echo 已关联远程仓库：%GIT_REMOTE_URL%
) else (
    echo 已关联远程仓库，跳过关联步骤
)

:: 推送到master分支（和本地保持一致）
git push -u origin master

echo ==========================================
echo 操作完成！按任意键关闭窗口
echo ==========================================
pause