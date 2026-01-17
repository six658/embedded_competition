const express = require('express');
const bodyParser = require('body-parser');
const mysql = require('mysql2/promise'); // 引入 mysql2 的承诺版本

const app = express();
const IPAddress = '192.168.43.158'; 
const UserName = 'ltbo99';
const PWD = 'hn123456Aa';
const DBName = 'mytest';

app.use(express.json());
app.use(bodyParser.json());
app.use(bodyParser.urlencoded({ extended: false }));

// 创建数据库连接池
const pool = mysql.createPool({
    host: IPAddress,
    port: 3306,
    user: UserName,
    password: PWD,
    database: DBName,
    waitForConnections: true,
    connectionLimit: 10,
    queueLimit: 0
});

// 处理 get 请求。查询 watertest 表中的所有数据并返回
app.get('/getUser', async (req, res) => {
    try {
        // 从连接池获取连接并执行查询
        const [results] = await pool.execute("SELECT * FROM watertest");
        res.json(results);
        console.log(results);
    } catch (error) {
        console.error(error);
        res.status(500).json({ message: 'Error retrieving data' });
    }
});

// 新增的保存数据的 POST 路由
app.post('/saveData', async (req, res) => {
    try {
        const { PH, turbidity, time } = req.body;
        const query = 'INSERT INTO watertest (PH, turbidity, colltime) VALUES (?,?,?)';
        const [result] = await pool.execute(query, [PH, turbidity, time]);
        res.status(200).json({ message: 'Data saved successfully', insertId: result.insertId });
    } catch (error) {
        console.error('Error saving data:', error);
        res.status(500).json({ message: 'Error saving data' });
    }
});

app.listen(3000, () => {
    console.log('server running at http://' + IPAddress + ':3000');
});