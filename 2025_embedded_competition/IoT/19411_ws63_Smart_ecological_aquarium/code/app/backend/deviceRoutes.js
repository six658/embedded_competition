import express from 'express';
import * as deviceController from '../controllers/deviceController.js';

    const router = express.Router();

router.get('/shadow', deviceController.getDeviceShadow);
router.post('/command', deviceController.sendCommand);
    
export default router;
