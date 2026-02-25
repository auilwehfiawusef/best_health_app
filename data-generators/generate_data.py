"""
PULSE — Galaxy Watch 8 Fake Data Generator (Python)
Run: python generate_data.py
     python generate_data.py --athlete "Jane Smith" --days 14 --out ../sample-data
"""
import csv, math, random, argparse
from datetime import datetime, timedelta
from pathlib import Path

DEFAULT_ATHLETE = "Jordan Rivera"
DEFAULT_DAYS    = 7
DEFAULT_OUT     = "../sample-data"
DEVICE          = "Galaxy Watch 8"
FIRMWARE        = "R900FXXU3CXA1"
random.seed(42)

def fmt_dt(dt): return dt.strftime("%Y-%m-%d %H:%M:%S")
def fmt_date(dt): return dt.strftime("%Y-%m-%d")

def gen_steps(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        daily_goal = 12000
        daily_total = int(max(3000, min(18000, random.gauss(10500, 1800))))
        hourly = []
        for h in range(24):
            if h < 6 or h > 22: hourly.append(0); continue
            w = abs(math.sin((h - 6) / 16 * math.pi)) + random.uniform(0, 0.3)
            hourly.append(max(0, int(w * daily_total / 10) + random.randint(-200, 200)))
        s = sum(x for x in hourly if x > 0) or 1
        hourly = [int(x * daily_total / s) if x > 0 else 0 for x in hourly]
        for h, count in enumerate(hourly):
            ts = datetime(date.year, date.month, date.day, h, 0, 0)
            rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"hour":h,"steps":count,"daily_total":daily_total,"daily_goal":daily_goal,"distance_km":round(daily_total*0.000762,2),"athlete":athlete,"device":DEVICE})
    _write(out_dir/"steps.csv", rows, ["timestamp","date","hour","steps","daily_total","daily_goal","distance_km","athlete","device"])
    print(f"  ✓ steps.csv ({len(rows)} rows)")

def gen_heart_rate(athlete, days, base_date, out_dir):
    rows = []
    resting_hr = random.randint(54, 64)
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        for minute in range(0, 1440, 5):
            h, m = divmod(minute, 60)
            ts = datetime(date.year, date.month, date.day, h, m, 0)
            if h < 6 or h >= 23: hr = random.gauss(resting_hr - 5, 3)
            elif h < 9: hr = random.gauss(resting_hr + 10, 6)
            elif 14 <= h < 16 and d % 2 == 0: hr = random.gauss(145, 20)
            else: hr = random.gauss(resting_hr + 15, 8)
            hr = max(40, min(200, int(hr)))
            zone = "Zone 1 - Rest" if hr < 100 else "Zone 2 - Fat Burn" if hr < 120 else "Zone 3 - Aerobic" if hr < 140 else "Zone 4 - Threshold" if hr < 160 else "Zone 5 - VO2 Max"
            hrv = max(20, int(random.gauss(62, 12))) if (h >= 23 or h < 6) else ""
            rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"heart_rate":hr,"zone":zone,"resting_hr":resting_hr,"hrv_ms":hrv,"athlete":athlete,"device":DEVICE})
    _write(out_dir/"heart_rate.csv", rows, ["timestamp","date","heart_rate","zone","resting_hr","hrv_ms","athlete","device"])
    print(f"  ✓ heart_rate.csv ({len(rows)} rows)")

def gen_calories(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        basal = random.randint(1400, 1600); active = random.randint(400, 1100)
        rows.append({"date":fmt_date(date),"active_calories":active,"basal_calories":basal,"total_calories":active+basal,"daily_goal":2500,"fat_calories":int(active*0.37),"carb_calories":int(active*0.63),"athlete":athlete,"device":DEVICE})
    _write(out_dir/"calories.csv", rows, ["date","active_calories","basal_calories","total_calories","daily_goal","fat_calories","carb_calories","athlete","device"])
    print(f"  ✓ calories.csv ({len(rows)} rows)")

def gen_active_minutes(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        light = random.randint(120,300); moderate = random.randint(40,90); vigorous = random.randint(10,40)
        rows.append({"date":fmt_date(date),"light_minutes":light,"moderate_minutes":moderate,"vigorous_minutes":vigorous,"total_active":light+moderate+vigorous,"goal_minutes":90,"athlete":athlete,"device":DEVICE})
    _write(out_dir/"active_minutes.csv", rows, ["date","light_minutes","moderate_minutes","vigorous_minutes","total_active","goal_minutes","athlete","device"])
    print(f"  ✓ active_minutes.csv ({len(rows)} rows)")

def gen_ecg(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        ts = datetime(date.year, date.month, date.day, 9, 0, 0)
        rhythm = "Sinus Rhythm" if random.random() < 0.9 else "Inconclusive"
        rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"rhythm":rhythm,"afib_detected":"false","qrs_ms":random.randint(80,100),"pr_interval_ms":random.randint(120,200),"qt_interval_ms":random.randint(350,440),"heart_rate_bpm":random.randint(58,75),"axis_degrees":random.randint(30,75),"classification":"Normal" if rhythm=="Sinus Rhythm" else "Inconclusive","athlete":athlete,"device":DEVICE,"firmware":FIRMWARE})
    _write(out_dir/"ecg.csv", rows, ["timestamp","date","rhythm","afib_detected","qrs_ms","pr_interval_ms","qt_interval_ms","heart_rate_bpm","axis_degrees","classification","athlete","device","firmware"])
    print(f"  ✓ ecg.csv ({len(rows)} rows)")

def gen_spo2(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        for h in range(22, 30):
            ah = h % 24
            for minute in [0, 30]:
                ts = datetime(date.year, date.month, date.day, ah, minute, 0)
                spo2 = max(90, min(100, int(random.gauss(97, 1.2))))
                rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"spo2_pct":spo2,"mode":"continuous_sleep","status":"Normal" if spo2>=95 else "Low","athlete":athlete,"device":DEVICE})
        for _ in range(random.randint(2,3)):
            h = random.randint(8,21); m = random.choice([0,15,30,45])
            ts = datetime(date.year, date.month, date.day, h, m, 0)
            spo2 = max(93, min(100, int(random.gauss(97, 0.8))))
            rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"spo2_pct":spo2,"mode":"spot_check","status":"Normal" if spo2>=95 else "Low","athlete":athlete,"device":DEVICE})
    _write(out_dir/"spo2.csv", rows, ["timestamp","date","spo2_pct","mode","status","athlete","device"])
    print(f"  ✓ spo2.csv ({len(rows)} rows)")

def gen_sleep(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        total = round(max(4.5, min(9.5, random.gauss(7.2, 0.8))), 1)
        deep = round(total * random.uniform(0.18, 0.26), 1)
        rem = round(total * random.uniform(0.20, 0.27), 1)
        awake = round(random.uniform(0.1, 0.4), 1)
        light = round(max(0.5, total - deep - rem - awake), 1)
        score = int(min(100, max(40, 70+(deep/1.8)*8+(rem/1.8)*6+(total/8)*10-(awake*5)+random.uniform(-5,5))))
        ahi = round(max(0, random.gauss(3.2, 1.0)), 1)
        rows.append({"date":fmt_date(date),"bedtime":fmt_dt(datetime(date.year,date.month,date.day,22,random.randint(0,59),0)),"wake_time":fmt_dt(datetime(date.year,date.month,date.day+1,6,random.randint(0,59),0)),"total_hours":total,"deep_hours":deep,"rem_hours":rem,"light_hours":light,"awake_hours":awake,"sleep_score":score,"sleep_apnea_ahi":ahi,"apnea_class":"None" if ahi<1 else "Mild" if ahi<5 else "Moderate","snoring_min":random.randint(0,40),"athlete":athlete,"device":DEVICE})
    _write(out_dir/"sleep.csv", rows, ["date","bedtime","wake_time","total_hours","deep_hours","rem_hours","light_hours","awake_hours","sleep_score","sleep_apnea_ahi","apnea_class","snoring_min","athlete","device"])
    print(f"  ✓ sleep.csv ({len(rows)} rows)")

def gen_stress(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        for minute in range(0, 1440, 15):
            h, m = divmod(minute, 60)
            ts = datetime(date.year, date.month, date.day, h, m, 0)
            if h < 6: level = random.gauss(20, 5)
            elif (9 <= h < 12) or (14 <= h < 17): level = random.gauss(50, 15)
            else: level = random.gauss(35, 10)
            level = max(0, min(100, int(level)))
            cat = "Low" if level < 25 else "Moderate" if level < 50 else "High" if level < 75 else "Very High"
            rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"stress":level,"category":cat,"athlete":athlete,"device":DEVICE})
    _write(out_dir/"stress.csv", rows, ["timestamp","date","stress","category","athlete","device"])
    print(f"  ✓ stress.csv ({len(rows)} rows)")

def gen_body_composition(athlete, days, base_date, out_dir):
    rows = []
    weight = round(random.gauss(68.5, 0.3), 1)
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        weight += round(random.uniform(-0.2, 0.2), 1)
        height = 172; bmi = round(weight / ((height/100)**2), 1)
        fat_pct = round(random.gauss(18.2, 0.3), 1)
        rows.append({"date":fmt_date(date),"weight_kg":round(weight,1),"height_cm":height,"bmi":bmi,"body_fat_pct":fat_pct,"muscle_mass_kg":round(weight*(1-fat_pct/100)*0.85,1),"water_pct":round(random.gauss(58,0.5),1),"bone_mass_kg":round(random.gauss(2.8,0.05),2),"visceral_fat":random.randint(3,5),"bmr_kcal":random.randint(1430,1520),"skeletal_muscle_pct":round(random.gauss(44,0.3),1),"athlete":athlete,"device":DEVICE})
    _write(out_dir/"body_composition.csv", rows, ["date","weight_kg","height_cm","bmi","body_fat_pct","muscle_mass_kg","water_pct","bone_mass_kg","visceral_fat","bmr_kcal","skeletal_muscle_pct","athlete","device"])
    print(f"  ✓ body_composition.csv ({len(rows)} rows)")

def gen_blood_pressure(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        for _ in range(random.randint(2,3)):
            h = random.choice([7,8,12,18,20]); m = random.randint(0,59)
            ts = datetime(date.year, date.month, date.day, h, m, 0)
            sys = random.randint(112,128); dia = random.randint(72,82)
            cls = "Normal" if sys<120 and dia<80 else "Elevated" if sys<130 else "High Stage 1"
            rows.append({"timestamp":fmt_dt(ts),"date":fmt_date(date),"systolic_mmhg":sys,"diastolic_mmhg":dia,"pulse_bpm":random.randint(60,75),"classification":cls,"athlete":athlete,"device":DEVICE})
    _write(out_dir/"blood_pressure.csv", rows, ["timestamp","date","systolic_mmhg","diastolic_mmhg","pulse_bpm","classification","athlete","device"])
    print(f"  ✓ blood_pressure.csv ({len(rows)} rows)")

def gen_energy_score(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        rows.append({"date":fmt_date(date),"energy_score":max(30,min(100,int(random.gauss(76,10)))),"readiness_score":max(30,min(100,int(random.gauss(80,8)))),"recovery_score":max(30,min(100,int(random.gauss(74,9)))),"hrv_contribution":max(0,min(100,int(random.gauss(72,10)))),"sleep_contribution":max(0,min(100,int(random.gauss(78,8)))),"activity_balance":max(0,min(100,int(random.gauss(68,12)))),"athlete":athlete,"device":DEVICE})
    _write(out_dir/"energy_score.csv", rows, ["date","energy_score","readiness_score","recovery_score","hrv_contribution","sleep_contribution","activity_balance","athlete","device"])
    print(f"  ✓ energy_score.csv ({len(rows)} rows)")

def gen_antioxidant(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        score = round(max(1.0, min(5.0, random.gauss(4.2, 0.3))), 1)
        level = "Low" if score<2 else "Adequate" if score<3.5 else "Good" if score<4.5 else "Excellent"
        rows.append({"date":fmt_date(date),"antioxidant_score":score,"carotenoid_level":level,"measurement_type":"skin_spectroscopy","athlete":athlete,"device":DEVICE})
    _write(out_dir/"antioxidant.csv", rows, ["date","antioxidant_score","carotenoid_level","measurement_type","athlete","device"])
    print(f"  ✓ antioxidant.csv ({len(rows)} rows)")

def gen_fall_detection(athlete, days, base_date, out_dir):
    rows = []
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        events = 1 if random.random() < 0.05 else 0
        rows.append({"date":fmt_date(date),"fall_events":events,"hard_impact_events":events,"sos_triggered":"true" if events>0 and random.random()<0.3 else "false","status":"Event Detected" if events>0 else "Normal","athlete":athlete,"device":DEVICE})
    _write(out_dir/"fall_detection.csv", rows, ["date","fall_events","hard_impact_events","sos_triggered","status","athlete","device"])
    print(f"  ✓ fall_detection.csv ({len(rows)} rows)")

def gen_menstrual_cycle(athlete, days, base_date, out_dir):
    rows = []
    cycle_start = base_date - timedelta(days=13)
    for d in range(days):
        date = base_date - timedelta(days=days - 1 - d)
        cycle_day = ((date - cycle_start).days % 28) + 1
        phase = "Menstruation" if cycle_day<=5 else "Follicular" if cycle_day<=13 else "Ovulation" if cycle_day<=16 else "Luteal"
        rows.append({"date":fmt_date(date),"cycle_day":cycle_day,"cycle_length":28,"phase":phase,"period_active":"true" if cycle_day<=5 else "false","fertile_window":"true" if 11<=cycle_day<=14 else "false","ovulation":"true" if cycle_day==14 else "false","next_period_days":28-cycle_day,"symptom_notes":"","athlete":athlete,"device":DEVICE})
    _write(out_dir/"menstrual_cycle.csv", rows, ["date","cycle_day","cycle_length","phase","period_active","fertile_window","ovulation","next_period_days","symptom_notes","athlete","device"])
    print(f"  ✓ menstrual_cycle.csv ({len(rows)} rows)")

def _write(path, rows, fieldnames):
    with open(path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader(); writer.writerows(rows)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--athlete", default=DEFAULT_ATHLETE)
    parser.add_argument("--days", type=int, default=DEFAULT_DAYS)
    parser.add_argument("--out", default=DEFAULT_OUT)
    args = parser.parse_args()
    out_dir = Path(args.out); out_dir.mkdir(parents=True, exist_ok=True)
    base_date = datetime.today().replace(hour=0,minute=0,second=0,microsecond=0)
    print(f"\n🏃 PULSE Data Generator (Python)\n   Athlete: {args.athlete}\n   Days: {args.days}\n   Output: {out_dir.resolve()}\n")
    gen_steps(args.athlete, args.days, base_date, out_dir)
    gen_heart_rate(args.athlete, args.days, base_date, out_dir)
    gen_calories(args.athlete, args.days, base_date, out_dir)
    gen_active_minutes(args.athlete, args.days, base_date, out_dir)
    gen_ecg(args.athlete, args.days, base_date, out_dir)
    gen_spo2(args.athlete, args.days, base_date, out_dir)
    gen_sleep(args.athlete, args.days, base_date, out_dir)
    gen_stress(args.athlete, args.days, base_date, out_dir)
    gen_body_composition(args.athlete, args.days, base_date, out_dir)
    gen_blood_pressure(args.athlete, args.days, base_date, out_dir)
    gen_energy_score(args.athlete, args.days, base_date, out_dir)
    gen_antioxidant(args.athlete, args.days, base_date, out_dir)
    gen_fall_detection(args.athlete, args.days, base_date, out_dir)
    gen_menstrual_cycle(args.athlete, args.days, base_date, out_dir)
    print(f"\n✅ Done! 14 CSV files written to: {out_dir.resolve()}")

if __name__ == "__main__":
    main()
