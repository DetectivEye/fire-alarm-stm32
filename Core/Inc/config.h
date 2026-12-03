#ifndef CONFIG_H
#define CONFIG_H

/* ===================== Simülasyon ===================== */
/* 1: Sensör verisi yazılımda üretilir (donanım gerekmez)
 * 0: Gerçek ADC değerleri kullanılır                     */
#define SIMULATION_MODE              1

/* ===================== ADC ===================== */
#define ADC_MAX_VALUE                4095U   /* 12 bit */
#define ADC_VREF_MV                  3300U   /* 3.3 V referans */

/* Arıza bölgesi: sağlam bir sensör bu uç değerlere inmez.
 * < 50   -> açık devre (kablo kopuk, hat pull-down ile 0'a çekilir)
 * > 4045 -> kısa devre (sinyal hattı beslemeye değmiş)           */
#define ADC_FAULT_LOW                50U
#define ADC_FAULT_HIGH               4045U

/* ===================== Sıcaklık sensörü ===================== */
/* LM35 tipi analog sensör varsayıldı: 10 mV / °C              */
#define TEMP_MV_PER_DEG              10U

/* Sıcaklıklar 10 ile çarpılmış tam sayı olarak tutulur
 * (570 = 57.0 °C). Float kullanmamak için.                   */
#define TEMP_ALARM_THRESHOLD_X10     570     /* 57.0 °C, EN 54-5 A1 sınıfına yakın */
#define TEMP_VALID_MAX_X10           1500    /* LM35 üst sınırı, üstü = geçersiz veri */

/* ===================== Duman sensörü ===================== */
/* ADC değeri 0-100 % "duman yoğunluğu"na ölçeklenir.
 * Gerçek sensörde kalibrasyon gerekir.                       */
#define SMOKE_ALARM_THRESHOLD_PCT    40U

/* ===================== Alarm mantığı ===================== */
#define ALARM_CONFIRM_COUNT          3U      /* Art arda kaç aşım gerekli */

#endif /* CONFIG_H */
