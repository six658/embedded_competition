Page({
    data: {
        sessions: [],
        loading: true,
        managingMode: false,
        selectedSessions: []
    },
    
    onLoad: function() {
        this.loadSessions();
    },
    
    // 加载历史会话
    loadSessions: function() {
        const app = getApp();
        const username = app.globalData.userInfo?.username;
        
        if (!username) {
            wx.showToast({ title: '请先登录', icon: 'none' });
            setTimeout(() => wx.navigateBack(), 1500);
            return;
        }
        
        wx.cloud.callFunction({
            name: 'userLogin',
            data: {
                type: 'getSessions',
                username: username
            },
            success: res => {
                if (res.result.code === 200) {
                    const validSessions = res.result.data.filter(session => {
                        return session.sessionId && 
                               session.username && 
                               Array.isArray(session.messages) && 
                               session.messages.length > 0 &&
                               session.loginTime &&
                               session.saveTime;
                    }).map(session => {
                        const formattedTime = this.formatTime(session.loginTime);
                        return { ...session, formattedLoginTime: formattedTime };
                    });
                    
                    this.setData({
                        sessions: validSessions,
                        loading: false
                    });
                } else {
                    wx.showToast({ title: '加载失败: ' + res.result.message, icon: 'none' });
                }
            },
            fail: err => {
                wx.showToast({ title: '加载失败', icon: 'none' });
                this.setData({ loading: false });
            }
        });
    },
    
    // 查看会话详情
    viewSession: function(e) {
        if (!this.data.managingMode) {
            const sessionId = e.currentTarget.dataset.id;
            wx.navigateTo({
                url: `/pages/sessionDetail/sessionDetail?sessionId=${sessionId}`
            });
        }
    },
    
    // 进入/退出管理模式
    toggleManageMode: function() {
        this.setData({ 
            managingMode: !this.data.managingMode,
            selectedSessions: [] 
        });
    },
    
    // 选择会话
    toggleSessionSelection: function(e) {
        const sessionId = e.currentTarget.dataset.id;
        console.log('toggleSessionSelection event triggered');
        console.log('Current target dataset:', e.currentTarget.dataset);
        let selectedSessions = [...this.data.selectedSessions];
        const index = selectedSessions.indexOf(sessionId);
        
        if (index > -1) {
            selectedSessions.splice(index, 1);
        } else {
            selectedSessions.push(sessionId);
        }
        
        this.setData({ selectedSessions });
        console.log('Updated selectedSessions:', selectedSessions);
    },
    
    // 删除选中的会话
    deleteSessions: function() {
        if (this.data.selectedSessions.length === 0) {
            wx.showToast({ title: '请选择要删除的会话', icon: 'none' });
            return;
        }
        
        wx.showModal({
            title: '确认删除',
            content: `确定要删除选中的 ${this.data.selectedSessions.length} 条会话记录吗？`,
            success: res => {
                if (res.confirm) {
                    wx.vibrateShort({ type: 'heavy' });
                    
                    const sessions = this.data.sessions.map(session => {
                        if (this.data.selectedSessions.includes(session.sessionId)) {
                            return { ...session, deleting: true };
                        }
                        return session;
                    });
                    
                    this.setData({ sessions });
                    
                    setTimeout(() => {
                        this.performDelete();
                    }, 300);
                }
            }
        });
    },
    
    performDelete: function() {
        wx.showLoading({ title: '删除中...' });
        
        wx.cloud.callFunction({
            name: 'userLogin',
            data: {
                type: 'deleteSessions',
                sessionIds: this.data.selectedSessions
            },
            success: res => {
                wx.hideLoading();
                if (res.result.code === 200) {
                    const updatedSessions = this.data.sessions.filter(session => 
                        !this.data.selectedSessions.includes(session.sessionId)
                    );
                    
                    this.setData({
                        sessions: updatedSessions,
                        managingMode: false,
                        selectedSessions: []
                    });
                    
                    wx.showToast({ 
                        title: `成功删除 ${res.result.message.match(/\d+/)[0]} 条记录`, 
                        icon: 'success',
                        duration: 2000
                    });
                } else {
                    wx.showToast({ title: '删除失败: ' + res.result.message, icon: 'none' });
                }
            },
            fail: err => {
                wx.hideLoading();
                wx.showToast({ title: '删除失败: ' + err.errMsg, icon: 'none' });
            }
        });
    },
    
    // 返回首页
    goBack: function() {
        wx.navigateBack();
    },
    
    // 格式化时间
    formatTime: function(timestamp) {
        const date = new Date(timestamp);
        const now = new Date();
        const isToday = date.toDateString() === now.toDateString();
        
        if (isToday) {
            return `今天 ${date.getHours().toString().padStart(2, '0')}:${date.getMinutes().toString().padStart(2, '0')}`;
        } else {
            return `${date.getFullYear()}-${(date.getMonth()+1).toString().padStart(2, '0')}-${date.getDate().toString().padStart(2, '0')}`;
        }
    },
});