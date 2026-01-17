package com.zzm.haisi.service;

import com.zzm.haisi.dao.IotDataRepository;
import com.zzm.haisi.pojo.IotData;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.math.BigDecimal;

import org.springframework.stereotype.Service;
import java.math.BigDecimal;

@Service
public class IotDataService {

    private final IotDataRepository iotDataRepository;
    private static final double X_PI = 3.14159265358979324 * 3000.0 / 180.0;
    private static final double PI = 3.1415926535897932384626;
    private static final double A = 6378245.0;
    private static final double EE = 0.00669342162296594323;
    @Autowired
    public IotDataService(IotDataRepository iotDataRepository) {
        this.iotDataRepository = iotDataRepository;
    }

    // 将GPS设备的度、分格式转化为度数格式
    // 将GPS设备的度、分格式转化为度数格式
    private BigDecimal convertToDegrees(String rawCoordinate) {
        try {
            int degreePartLength = rawCoordinate.indexOf(".") - 2;
            int degreePart = Integer.parseInt(rawCoordinate.substring(0, degreePartLength));
            double minutePart = Double.parseDouble(rawCoordinate.substring(degreePartLength)) / 60;
            return BigDecimal.valueOf(degreePart + minutePart).setScale(6, BigDecimal.ROUND_HALF_UP);
        } catch (StringIndexOutOfBoundsException | NumberFormatException ex) {
            return BigDecimal.ZERO.setScale(6, BigDecimal.ROUND_HALF_UP);
        }
    }





    // 将WGS84坐标系的坐标转换为BD09坐标系

    private BigDecimal[] wgs84ToBd09(BigDecimal wgLat, BigDecimal wgLon) {
        double[] gcj02 = wgs84ToGcj02(wgLat.doubleValue(), wgLon.doubleValue());
        double[] bd09 = gcj02ToBd09(gcj02[0], gcj02[1]);
        BigDecimal[] result = new BigDecimal[2];
        result[0] = BigDecimal.valueOf(bd09[0]).setScale(6, BigDecimal.ROUND_HALF_UP);
        result[1] = BigDecimal.valueOf(bd09[1]).setScale(6, BigDecimal.ROUND_HALF_UP);
        return result;
    }

    private double[] wgs84ToGcj02(double lat, double lon) {
        double dLat = transformLat(lon - 105.0, lat - 35.0);
        double dLon = transformLon(lon - 105.0, lat - 35.0);
        double radLat = lat / 180.0 * PI;
        double magic = Math.sin(radLat);
        magic = 1 - EE * magic * magic;
        double sqrtMagic = Math.sqrt(magic);
        dLat = (dLat * 180.0) / ((A * (1 - EE)) / (magic * sqrtMagic) * PI);
        dLon = (dLon * 180.0) / (A / sqrtMagic * Math.cos(radLat) * PI);
        double mgLat = lat + dLat;
        double mgLon = lon + dLon;
        return new double[]{mgLat, mgLon};
    }

    private double[] gcj02ToBd09(double lat, double lon) {
        double z = Math.sqrt(lon * lon + lat * lat) + 0.00002 * Math.sin(lat * X_PI);
        double theta = Math.atan2(lat, lon) + 0.000003 * Math.cos(lon * X_PI);
        double bdLon = z * Math.cos(theta) + 0.0065;
        double bdLat = z * Math.sin(theta) + 0.006;
        return new double[]{bdLat, bdLon};
    }

    private double transformLat(double x, double y) {
        double ret = -100.0 + 2.0 * x + 3.0 * y + 0.2 * y * y + 0.1 * x * y + 0.2 * Math.sqrt(Math.abs(x));
        ret += (20.0 * Math.sin(6.0 * x * PI) + 20.0 * Math.sin(2.0 * x * PI)) * 2.0 / 3.0;
        ret += (20.0 * Math.sin(y * PI) + 40.0 * Math.sin(y / 3.0 * PI)) * 2.0 / 3.0;
        ret += (160.0 * Math.sin(y / 12.0 * PI) + 320 * Math.sin(y / 30.0 * PI)) * 2.0 / 3.0;
        return ret;
    }

    private double transformLon(double x, double y) {
        double ret = 300.0 + x + 2.0 * y + 0.1 * x * x + 0.1 * x * y + 0.1 * Math.sqrt(Math.abs(x));
        ret += (20.0 * Math.sin(6.0 * x * PI) + 20.0 * Math.sin(2.0 * x * PI)) * 2.0 / 3.0;
        ret += (20.0 * Math.sin(x * PI) + 40.0 * Math.sin(x / 3.0 * PI)) * 2.0 / 3.0;
        ret += (150.0 * Math.sin(x / 12.0 * PI) + 300.0 * Math.sin(x / 30.0 * PI)) * 2.0 / 3.0;
        return ret;
    }


    public IotData getLatestRecord() {
        IotData latestRecord = iotDataRepository.findLatestRecord();
        if (latestRecord != null) {
            String rawLatitude = latestRecord.getLatitude();
            String rawLongitude = latestRecord.getLongitude();
            BigDecimal latitude = convertToDegrees(rawLatitude);
            BigDecimal longitude = convertToDegrees(rawLongitude);

            BigDecimal[] bd09 = wgs84ToBd09(latitude, longitude);
            latestRecord.setLatitude(bd09[0].toString());
            latestRecord.setLongitude(bd09[1].toString());

        }
        return latestRecord;
    }
}

