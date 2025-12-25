# Assignment 4 – Processing Fixed Length Record Data with Threads

Welcome to your fourth homework assignment.  

**NOTE:** The GitHub due date is the CUTOFF time and **not** the actual due date. See Canvas for the actual due date.

**Assignment Purpose and Learning Outcomes:**


The output should be well formatted and columnar with clear headings.   This is a short example (having all time differences in seconds) of what the output can look like:

```
Financial District/South Beach   -  OnScene Time - Received Time

       Call Type        | count  | min |  LB  | Q1 | med |  mean  |  Q3 | UB  | max  | IQR | stddev
                   TOTAL| 180014 |    2|    2|  547| 1253| 4888.61| 3544| 8039|358010| 2997|13400.84 
            PASSING CALL|      2 | 1196| 1196| 1196| 1204| 1204.00| 1212| 1212|  1212|   16|    8.00 
     TRAF VIOLATION CITE|   4043 |   38|   38| 1992| 3926|11493.94| 8608|18532| 95212| 6616|18869.26 
              TRESPASSER|  15718 |    2|    2| 1028| 2455| 6475.15| 5925|13270|157772| 4897|12509.35 
               TOW TRUCK|   2098 |  237|  237| 1591| 2452| 3439.97| 3893| 7346| 96987| 2302| 5101.32 
          MEET W/OFFICER|    389 |   47|   47|  276|  543| 1934.59| 1239| 2683| 44121|  963| 6226.56 
         FIGHT NO WEAPON|  15881 |   25|   25|  486|  926| 2730.93| 2237| 4863|131587| 1751| 7206.98 
       SUSPICIOUS PERSON|   7288 |    5|    5|  953| 2119| 5452.57| 5204|11580|102741| 4251|10619.81 
        WELL BEING CHECK|  11369 |   31|   31|  516|  929| 2512.18| 2011| 4253| 79871| 1495| 6595.46 
      HOMELESS COMPLAINT|   8227 |    6|    6| 1671| 4115|12422.25| 9586|21458|355637| 7915|27710.22 
              AIDED CASE|     89 |    5|    5|  302|  637| 2715.80| 1556| 3437| 59646| 1254| 8083.75 
      TRAF VIOLATION TOW|    806 |   84|   84| 1495| 2399| 4678.68| 4382| 8712| 74785| 2887| 9027.51 
             PETTY THEFT|   7606 |    2|    2|  951| 2927| 7766.05| 7580|17523|146296| 6629|14412.50 
           AUDIBLE ALARM|  17834 |   62|   62|  536| 1045| 2529.66| 2199| 4693|139390| 1663| 6600.01 
            TRAFFIC STOP|      2 |   94|   94|   94|  422|  422.50|  751|  751|   751|  657|  328.50 
          PERSON W/KNIFE|   2361 |   32|   32|  272|  405|  773.45|  604| 1102| 46208|  332| 2913.69 
             GRAND THEFT|   1462 |   34|   34|  791| 2788| 7709.38| 8024|18873|101129| 7233|14236.61 
          NOISE NUISANCE|   4518 |   73|   73| 1848| 4875|13092.30|12243|27835|149037|10395|19582.73 
      AUTO BOOST / STRIP|   3530 |   18|   18|  452|  867| 5618.70| 3395| 7809|145421| 2943|13829.78 
    MEET W/CITY EMPLOYEE|   5538 |    8|    8|  365|  649| 1551.58| 1281| 2655|130117|  916| 4784.13 
                 ROBBERY|    686 |   24|   24|  278|  415| 1743.37|  689| 1305| 85582|  411| 7366.81 
          COMPLAINT UNKN|  10649 |   55|   55|  772| 1492| 2666.33| 2901| 6094| 72427| 2129| 5144.31 
             PANIC ALARM|    724 |   76|   76|  281|  410|  722.73|  588| 1048| 44043|  307| 3225.04 
     SILENT HOLDUP ALARM|   1334 |   60|   60|  245|  356|  463.70|  534|  967| 43383|  289| 1215.28 
     
     
