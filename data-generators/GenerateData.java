/**
 * PULSE — Galaxy Watch 8 Fake Data Generator (Java)
 * Compile: javac GenerateData.java
 * Run:     java GenerateData
 *          java GenerateData --athlete "Alex Chen" --days 14 --out ../sample-data
 * Requires: Java 11+
 */
import java.io.*;
import java.nio.file.*;
import java.time.*;
import java.time.format.*;
import java.util.*;

public class GenerateData {
    static final String DEFAULT_ATHLETE = "Jordan Rivera";
    static final int    DEFAULT_DAYS    = 7;
    static final String DEFAULT_OUT     = "../sample-data";
    static final String DEVICE          = "Galaxy Watch 8";
    static final String FIRMWARE        = "R900FXXU3CXA1";
    static final DateTimeFormatter DT_FMT   = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");
    static final DateTimeFormatter DATE_FMT = DateTimeFormatter.ofPattern("yyyy-MM-dd");
    static final Random RNG = new Random(42);

    public static void main(String[] args) throws IOException {
        String athlete = DEFAULT_ATHLETE; int days = DEFAULT_DAYS; Path outDir = Paths.get(DEFAULT_OUT);
        for (int i = 0; i < args.length - 1; i++) {
            switch (args[i]) { case "--athlete" -> athlete = args[++i]; case "--days" -> days = Integer.parseInt(args[++i]); case "--out" -> outDir = Paths.get(args[++i]); }
        }
        Files.createDirectories(outDir); LocalDate baseDate = LocalDate.now();
        System.out.println("\n🏃 PULSE Data Generator (Java)\n   Athlete: " + athlete + "\n   Days: " + days + "\n   Output: " + outDir.toAbsolutePath() + "\n");
        genSteps(athlete,days,baseDate,outDir); genHeartRate(athlete,days,baseDate,outDir); genCalories(athlete,days,baseDate,outDir);
        genActiveMinutes(athlete,days,baseDate,outDir); genEcg(athlete,days,baseDate,outDir); genSpo2(athlete,days,baseDate,outDir);
        genSleep(athlete,days,baseDate,outDir); genStress(athlete,days,baseDate,outDir); genBodyComposition(athlete,days,baseDate,outDir);
        genBloodPressure(athlete,days,baseDate,outDir); genEnergyScore(athlete,days,baseDate,outDir); genAntioxidant(athlete,days,baseDate,outDir);
        genFallDetection(athlete,days,baseDate,outDir); genMenstrualCycle(athlete,days,baseDate,outDir);
        System.out.println("\n✅ Done! 14 CSV files written to: " + outDir.toAbsolutePath());
    }

    static void genSteps(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h = {"timestamp","date","hour","steps","daily_total","daily_goal","distance_km","athlete","device"};
        List<String[]> rows = new ArrayList<>();
        for (int d = 0; d < days; d++) {
            LocalDate date = base.minusDays(days-1-d); int goal = 12000; int total = clamp((int)gauss(10500,1800),3000,18000);
            int[] hourly = new int[24];
            for (int i = 0; i < 24; i++) { if(i<6||i>22){hourly[i]=0;continue;} double w=Math.abs(Math.sin((i-6)/16.0*Math.PI))+RNG.nextDouble()*0.3; hourly[i]=clamp((int)(w*total/10)+RNG.nextInt(401)-200,0,9999); }
            int sum=Arrays.stream(hourly).sum(); if(sum==0)sum=1; for(int i=0;i<24;i++) hourly[i]=hourly[i]>0?hourly[i]*total/sum:0;
            for (int i = 0; i < 24; i++) { LocalDateTime ts=LocalDateTime.of(date,LocalTime.of(i,0)); rows.add(row(fmt(ts),fmtD(date),i,hourly[i],total,goal,round2(total*0.000762),a,DEVICE)); }
        }
        write(out.resolve("steps.csv"),h,rows); System.out.println("  ✓ steps.csv ("+rows.size()+" rows)");
    }

    static void genHeartRate(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h = {"timestamp","date","heart_rate","zone","resting_hr","hrv_ms","athlete","device"};
        List<String[]> rows = new ArrayList<>(); int rhr = 54+RNG.nextInt(11);
        for (int d = 0; d < days; d++) {
            LocalDate date = base.minusDays(days-1-d);
            for (int m = 0; m < 1440; m += 5) {
                int hh=m/60, mm=m%60; LocalDateTime ts=LocalDateTime.of(date,LocalTime.of(hh,mm)); int hr;
                if(hh<6||hh>=23) hr=(int)gauss(rhr-5,3); else if(hh<9) hr=(int)gauss(rhr+10,6); else if(hh>=14&&hh<16&&d%2==0) hr=(int)gauss(145,20); else hr=(int)gauss(rhr+15,8);
                hr=clamp(hr,40,200); String hrz=hr<100?"Zone 1 - Rest":hr<120?"Zone 2 - Fat Burn":hr<140?"Zone 3 - Aerobic":hr<160?"Zone 4 - Threshold":"Zone 5 - VO2 Max";
                String hrv=(hh>=23||hh<6)?String.valueOf(clamp((int)gauss(62,12),20,120)):"";
                rows.add(row(fmt(ts),fmtD(date),hr,hrz,rhr,hrv,a,DEVICE));
            }
        }
        write(out.resolve("heart_rate.csv"),h,rows); System.out.println("  ✓ heart_rate.csv ("+rows.size()+" rows)");
    }

    static void genCalories(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","active_calories","basal_calories","total_calories","daily_goal","fat_calories","carb_calories","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);int basal=1400+RNG.nextInt(201),active=400+RNG.nextInt(701);rows.add(row(fmtD(date),active,basal,active+basal,2500,(int)(active*.37),(int)(active*.63),a,DEVICE));}
        write(out.resolve("calories.csv"),h,rows); System.out.println("  ✓ calories.csv ("+rows.size()+" rows)");
    }

    static void genActiveMinutes(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","light_minutes","moderate_minutes","vigorous_minutes","total_active","goal_minutes","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);int l=120+RNG.nextInt(181),m=40+RNG.nextInt(51),v=10+RNG.nextInt(31);rows.add(row(fmtD(date),l,m,v,l+m+v,90,a,DEVICE));}
        write(out.resolve("active_minutes.csv"),h,rows); System.out.println("  ✓ active_minutes.csv ("+rows.size()+" rows)");
    }

    static void genEcg(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"timestamp","date","rhythm","afib_detected","qrs_ms","pr_interval_ms","qt_interval_ms","heart_rate_bpm","axis_degrees","classification","athlete","device","firmware"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);LocalDateTime ts=LocalDateTime.of(date,LocalTime.of(9,0));String rhy=RNG.nextInt(10)<9?"Sinus Rhythm":"Inconclusive";rows.add(row(fmt(ts),fmtD(date),rhy,"false",80+RNG.nextInt(21),120+RNG.nextInt(81),350+RNG.nextInt(91),58+RNG.nextInt(18),30+RNG.nextInt(46),rhy.equals("Sinus Rhythm")?"Normal":"Inconclusive",a,DEVICE,FIRMWARE));}
        write(out.resolve("ecg.csv"),h,rows); System.out.println("  ✓ ecg.csv ("+rows.size()+" rows)");
    }

    static void genSpo2(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"timestamp","date","spo2_pct","mode","status","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);for(int hh=22;hh<30;hh++){int ah=hh%24;for(int m:new int[]{0,30}){LocalDateTime ts=LocalDateTime.of(date,LocalTime.of(ah,m));int spo2=clamp((int)gauss(97,1.2),90,100);rows.add(row(fmt(ts),fmtD(date),spo2,"continuous_sleep",spo2>=95?"Normal":"Low",a,DEVICE));}}for(int i=0;i<2+RNG.nextInt(2);i++){int hh=8+RNG.nextInt(14),m=new int[]{0,15,30,45}[RNG.nextInt(4)];int spo2=clamp((int)gauss(97,.8),93,100);LocalDateTime ts=LocalDateTime.of(date,LocalTime.of(hh,m));rows.add(row(fmt(ts),fmtD(date),spo2,"spot_check",spo2>=95?"Normal":"Low",a,DEVICE));}}
        write(out.resolve("spo2.csv"),h,rows); System.out.println("  ✓ spo2.csv ("+rows.size()+" rows)");
    }

    static void genSleep(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","bedtime","wake_time","total_hours","deep_hours","rem_hours","light_hours","awake_hours","sleep_score","sleep_apnea_ahi","apnea_class","snoring_min","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);double tot=clamp(gauss(7.2,.8),4.5,9.5),deep=round1(tot*(0.18+RNG.nextDouble()*.08)),rem=round1(tot*(0.20+RNG.nextDouble()*.07)),awak=round1(0.1+RNG.nextDouble()*.3),light=Math.max(0.5,round1(tot-deep-rem-awak));int score=clamp((int)(70+(deep/1.8)*8+(rem/1.8)*6+(tot/8)*10-awak*5+gauss(0,5)),30,100);double ahi=round1(Math.max(0,gauss(3.2,1.0)));rows.add(row(fmtD(date),fmt(LocalDateTime.of(date,LocalTime.of(22,RNG.nextInt(60)))),fmt(LocalDateTime.of(date.plusDays(1),LocalTime.of(6,RNG.nextInt(60)))),round1(tot),deep,rem,light,awak,score,ahi,ahi<1?"None":ahi<5?"Mild":"Moderate",RNG.nextInt(41),a,DEVICE));}
        write(out.resolve("sleep.csv"),h,rows); System.out.println("  ✓ sleep.csv ("+rows.size()+" rows)");
    }

    static void genStress(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"timestamp","date","stress","category","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);for(int m=0;m<1440;m+=15){int hh=m/60,mm=m%60;int level;if(hh<6)level=(int)gauss(20,5);else if((hh>=9&&hh<12)||(hh>=14&&hh<17))level=(int)gauss(50,15);else level=(int)gauss(35,10);level=clamp(level,0,100);String cat=level<25?"Low":level<50?"Moderate":level<75?"High":"Very High";rows.add(row(fmt(LocalDateTime.of(date,LocalTime.of(hh,mm))),fmtD(date),level,cat,a,DEVICE));}}
        write(out.resolve("stress.csv"),h,rows); System.out.println("  ✓ stress.csv ("+rows.size()+" rows)");
    }

    static void genBodyComposition(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","weight_kg","height_cm","bmi","body_fat_pct","muscle_mass_kg","water_pct","bone_mass_kg","visceral_fat","bmr_kcal","skeletal_muscle_pct","athlete","device"};
        List<String[]> rows=new ArrayList<>(); double weight=gauss(68.5,.3);
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);weight+=(RNG.nextDouble()-.5)*.4;double bmi=round1(weight/(1.72*1.72)),fat=round1(gauss(18.2,.3)),muscle=round1(weight*(1-fat/100)*.85);rows.add(row(fmtD(date),round1(weight),172,bmi,fat,muscle,round1(gauss(58,.5)),round2(gauss(2.8,.05)),3+RNG.nextInt(3),1430+RNG.nextInt(91),round1(gauss(44,.3)),a,DEVICE));}
        write(out.resolve("body_composition.csv"),h,rows); System.out.println("  ✓ body_composition.csv ("+rows.size()+" rows)");
    }

    static void genBloodPressure(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"timestamp","date","systolic_mmhg","diastolic_mmhg","pulse_bpm","classification","athlete","device"};
        List<String[]> rows=new ArrayList<>(); int[] hrs={7,8,12,18,20};
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);for(int i=0;i<2+RNG.nextInt(2);i++){int hh=hrs[RNG.nextInt(5)],mm=RNG.nextInt(60),sys=112+RNG.nextInt(17),dia=72+RNG.nextInt(11);String cls=sys<120&&dia<80?"Normal":sys<130?"Elevated":"High Stage 1";rows.add(row(fmt(LocalDateTime.of(date,LocalTime.of(hh,mm))),fmtD(date),sys,dia,60+RNG.nextInt(16),cls,a,DEVICE));}}
        write(out.resolve("blood_pressure.csv"),h,rows); System.out.println("  ✓ blood_pressure.csv ("+rows.size()+" rows)");
    }

    static void genEnergyScore(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","energy_score","readiness_score","recovery_score","hrv_contribution","sleep_contribution","activity_balance","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);rows.add(row(fmtD(date),clamp((int)gauss(76,10),30,100),clamp((int)gauss(80,8),30,100),clamp((int)gauss(74,9),30,100),clamp((int)gauss(72,10),0,100),clamp((int)gauss(78,8),0,100),clamp((int)gauss(68,12),0,100),a,DEVICE));}
        write(out.resolve("energy_score.csv"),h,rows); System.out.println("  ✓ energy_score.csv ("+rows.size()+" rows)");
    }

    static void genAntioxidant(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","antioxidant_score","carotenoid_level","measurement_type","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);double score=clamp(gauss(4.2,.3),1.0,5.0);String lvl=score<2?"Low":score<3.5?"Adequate":score<4.5?"Good":"Excellent";rows.add(row(fmtD(date),round1(score),lvl,"skin_spectroscopy",a,DEVICE));}
        write(out.resolve("antioxidant.csv"),h,rows); System.out.println("  ✓ antioxidant.csv ("+rows.size()+" rows)");
    }

    static void genFallDetection(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","fall_events","hard_impact_events","sos_triggered","status","athlete","device"};
        List<String[]> rows=new ArrayList<>();
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);int ev=RNG.nextDouble()<0.05?1:0;rows.add(row(fmtD(date),ev,ev,ev>0&&RNG.nextDouble()<0.3?"true":"false",ev>0?"Event Detected":"Normal",a,DEVICE));}
        write(out.resolve("fall_detection.csv"),h,rows); System.out.println("  ✓ fall_detection.csv ("+rows.size()+" rows)");
    }

    static void genMenstrualCycle(String a, int days, LocalDate base, Path out) throws IOException {
        String[] h={"date","cycle_day","cycle_length","phase","period_active","fertile_window","ovulation","next_period_days","symptom_notes","athlete","device"};
        List<String[]> rows=new ArrayList<>(); LocalDate cs=base.minusDays(13);
        for(int d=0;d<days;d++){LocalDate date=base.minusDays(days-1-d);int cd=(int)((date.toEpochDay()-cs.toEpochDay())%28)+1;String phase=cd<=5?"Menstruation":cd<=13?"Follicular":cd<=16?"Ovulation":"Luteal";rows.add(row(fmtD(date),cd,28,phase,cd<=5?"true":"false",(cd>=11&&cd<=14)?"true":"false",cd==14?"true":"false",28-cd,"",a,DEVICE));}
        write(out.resolve("menstrual_cycle.csv"),h,rows); System.out.println("  ✓ menstrual_cycle.csv ("+rows.size()+" rows)");
    }

    static String fmt(LocalDateTime dt) { return dt.format(DT_FMT); }
    static String fmtD(LocalDate d) { return d.format(DATE_FMT); }
    static double gauss(double m, double s) { return m + RNG.nextGaussian() * s; }
    static int clamp(int v, int lo, int hi) { return Math.max(lo, Math.min(hi, v)); }
    static double clamp(double v, double lo, double hi) { return Math.max(lo, Math.min(hi, v)); }
    static double round1(double v) { return Math.round(v*10.0)/10.0; }
    static double round2(double v) { return Math.round(v*100.0)/100.0; }
    static String[] row(Object... vals) { String[] r=new String[vals.length]; for(int i=0;i<vals.length;i++) r[i]=String.valueOf(vals[i]); return r; }
    static void write(Path path, String[] header, List<String[]> rows) throws IOException {
        try(PrintWriter pw=new PrintWriter(Files.newBufferedWriter(path))){pw.println(String.join(",",header));for(String[] r:rows)pw.println(String.join(",",r));}
    }
}
