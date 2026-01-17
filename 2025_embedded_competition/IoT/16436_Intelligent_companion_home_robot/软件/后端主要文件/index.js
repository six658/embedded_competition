const express = require('express');
const router = express.Router();

// 示例：引入其他路由
// router.use('/auth', require('./auth'));
// router.use('/devices', require('./devices'));
// router.use('/rooms', require('./rooms'));
// router.use('/automation', require('./automation'));
// router.use('/users', require('./users'));

router.use('/auth', require('./auth'));
router.use('/devices', require('./devices'));
router.use('/rooms', require('./rooms'));
router.use('/automation', require('./automation'));
router.use('/users', require('./users'));
router.use('/motor', require('./motor'));

module.exports = router; 