import express from 'express';

const app = express();
const PORT = 3001; // 使用一个不同的端口以避免冲突

// 唯一的路由
app.get('/', (req, res) => {
  res.send('Minimal Express Server is working!');
});

app.listen(PORT, () => {
  console.log(`🚀 Minimal server is running on http://localhost:${PORT}`);
  
  // 使用最安全的方式检查路由
  setTimeout(() => {
    console.log("\n--- Registered Routes ---");
    if (app._router && app._router.stack) {
        const routes = app._router.stack
            .filter(layer => layer.route)
            .map(layer => ({
                path: layer.route.path,
                methods: Object.keys(layer.route.methods).join(', ').toUpperCase()
            }));
        if (routes.length > 0) {
            console.table(routes);
        } else {
            console.log("No routes registered.");
        }
    } else {
        console.log("Could not inspect router stack.");
    }
    console.log("-----------------------\n");
  }, 100);
}); 