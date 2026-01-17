import express from 'express';
import listEndpoints from 'express-list-endpoints';

const app = express();

app.get('/hello', (req, res) => {
  res.send('World');
});

app.listen(3001, () => {
  console.log('Minimal test server running on port 3001');
  console.log('Routes in minimal server:');
  console.table(listEndpoints(app));
}); 